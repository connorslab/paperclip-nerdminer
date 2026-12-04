#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <sys/time.h>
#include <time.h>
#include <array>
#include "HTTPClient.h"
#include "xbt_snapshot.h"
#include <list>
#include <mutex>
#include "mining.h"
#include "utils.h"
#include "monitor.h"
#include "drivers/storage/storage.h"
#include "drivers/devices/device.h"

extern uint32_t templates;
extern uint32_t Mhashes;
extern uint32_t totalKHashes;
extern uint32_t elapsedKHs;
extern uint64_t upTime;

extern uint32_t shares;
extern uint32_t valids;

extern double best_diff; // track best diff

//from saved config
extern TSettings Settings; 
bool invertColors = false;

// Some display drivers share this object. A negative count means unavailable.
pool_data pData{-1, "--", "--"};
unsigned long mPoolUpdate = 0;  // used by the ESP32-2432S028R worker screen

namespace {

constexpr char snapshotUrl[] = "https://xbt.live/api/snapshot";
constexpr time_t earliestClock = 1704067200;  // 2024-01-01 UTC, excludes an unset RTC
// GTS Root R4 from https://pki.goog/repo/certs/gtsr4.pem (xbt.live via WE1).
constexpr char xbtRootCA[] = R"PEM(-----BEGIN CERTIFICATE-----
MIICCTCCAY6gAwIBAgINAgPlwGjvYxqccpBQUjAKBggqhkjOPQQDAzBHMQswCQYD
VQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2VzIExMQzEUMBIG
A1UEAxMLR1RTIFJvb3QgUjQwHhcNMTYwNjIyMDAwMDAwWhcNMzYwNjIyMDAwMDAw
WjBHMQswCQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2Vz
IExMQzEUMBIGA1UEAxMLR1RTIFJvb3QgUjQwdjAQBgcqhkjOPQIBBgUrgQQAIgNi
AATzdHOnaItgrkO4NcWBMHtLSZ37wWHO5t5GvWvVYRg1rkDdc/eJkTBa6zzuhXyi
QHY7qca4R9gq55KRanPpsXI5nymfopjTX15YhmUPoYRlBtHci8nHc8iMai/lxKvR
HYqjQjBAMA4GA1UdDwEB/wQEAwIBhjAPBgNVHRMBAf8EBTADAQH/MB0GA1UdDgQW
BBSATNbrdP9JNqPV2Py1PsVq8JQdjDAKBggqhkjOPQQDAwNpADBmAjEA6ED/g94D
9J+uHXqnLrmvT/aDHQ4thQEd0dlq7A/Cr8deVl5c1RxYIigL9zC2L7F8AjEA8GE8
p/SgguMh1YQdc4acLa/KNJvxn7kjNuK8YAOdgLOaVsjh4rsUecrNIdSUtUlD
-----END CERTIFICATE-----
)PEM";

int64_t utcMillis() {
    timeval now{};
    gettimeofday(&now, nullptr);
    return static_cast<int64_t>(now.tv_sec) * 1000 + now.tv_usec / 1000;
}

std::array<int, 6> dateParts(const mbedtls_x509_time& t) {
    return {t.year, t.mon, t.day, t.hour, t.min, t.sec};
}

// The pinned Arduino-ESP32 SDK verifies the CA and hostname but is built
// without MBEDTLS_HAVE_TIME_DATE. Check certificate validity against SNTP UTC.
bool certificatesCurrent(const mbedtls_x509_crt* peer) {
    const time_t now = time(nullptr);
    tm utc{};
    if (!peer || !gmtime_r(&now, &utc)) return false;
    const mbedtls_x509_time at{utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
                               utc.tm_hour, utc.tm_min, utc.tm_sec};
    for (; peer; peer = peer->next) {
        if (dateParts(at) < dateParts(peer->valid_from) || dateParts(peer->valid_to) < dateParts(at))
            return false;
    }
    return true;
}

xbt::Snapshot fetchSnapshot() {
    WiFiClientSecure tls;
    tls.setCACert(xbtRootCA);
    tls.setHandshakeTimeout(5);  // seconds
    HTTPClient http;
    http.setConnectTimeout(5000);
    http.setTimeout(5000);
    // Request an unchunked body so ArduinoJson can read the network stream directly.
    http.useHTTP10(true);
    if (!http.begin(tls, snapshotUrl) || http.GET() != HTTP_CODE_OK ||
        !certificatesCurrent(tls.getPeerCertificate())) return {};
    return xbt::readSnapshot(http.getStream());
}

// Only the fetch task performs HTTPS. The display copies a small snapshot under
// a short lock so a DNS lookup or TLS handshake cannot stall touch or redraws.
std::mutex snapshotMutex;
xbt::Snapshot latestSnapshot;

void refreshSnapshots(void *) {
    for (;;) {
        const bool online = WiFi.status() == WL_CONNECTED && time(nullptr) >= earliestClock;
        const xbt::Snapshot update = online ? fetchSnapshot() : xbt::Snapshot{};
        {
            std::lock_guard<std::mutex> lock(snapshotMutex);
            latestSnapshot = update;
        }
        vTaskDelay(pdMS_TO_TICKS(online ? xbt::refreshMs : 1000));
    }
}

xbt::Snapshot currentSnapshot() {
    // Only the monitor calls this function. Headless miners never start a feed.
    static bool started = false;
    if (!started) {
        started = xTaskCreate(refreshSnapshots, "XBT-price", 8192, nullptr, 1, nullptr) == pdPASS;
    }
    if (!started || WiFi.status() != WL_CONNECTED) return {};
    const int64_t now = utcMillis();
    std::lock_guard<std::mutex> lock(snapshotMutex);
    return latestSnapshot.fresh(now) ? latestSnapshot : xbt::Snapshot{};
}

String displayPrice(const xbt::Snapshot& snapshot) {
    char buf[24];
    return xbt::priceText(snapshot.price, buf);
}

String displayFee(double fee) {
    if (!std::isfinite(fee)) return "--";
    String value(fee, 2);
    if (fee > 0 && value == "0.00") return "<0.01";
    while (value.endsWith("0")) value.remove(value.length() - 1);
    if (value.endsWith(".")) value.remove(value.length() - 1);
    return value;
}

bool localClock(tm& local) {
    const time_t now = time(nullptr);
    return now >= earliestClock && localtime_r(&now, &local);
}

String getTime() {
    tm local{};
    char text[6];
    return localClock(local) && strftime(text, sizeof(text), "%H:%M", &local) ? text : "--:--";
}

String getDate() {
    tm local{};
    char text[11];
    return localClock(local) && strftime(text, sizeof(text), "%d/%m/%Y", &local) ? text : "--";
}

} // namespace

String getCachedXbtPrice() {
    return displayPrice(currentSnapshot());
}

void setup_monitor(void) {
    // SNTP sets the system UTC used by TLS and source-age checks. The configured
    // timezone applies only when formatting the local display clock.
    configTime(Settings.Timezone * 3600, 0, "pool.ntp.org", "time.google.com");
}

enum EHashRateScale
{
  HashRateScale_99KH,
  HashRateScale_999KH,
  HashRateScale_9MH
};

static EHashRateScale s_hashrate_scale = HashRateScale_99KH;
static uint32_t s_skip_first = 3;
static double s_top_hashrate = 0.0;

static std::list<double> s_hashrate_avg_list;
static double s_hashrate_summ = 0.0;
static uint8_t s_hashrate_recalc = 0;

String getCurrentHashRate(unsigned long mElapsed)
{
  if (!mElapsed) return "--";
  double hashrate = (double)elapsedKHs * 1000.0 / (double)mElapsed;

  s_hashrate_summ += hashrate;
  s_hashrate_avg_list.push_back(hashrate);
  if (s_hashrate_avg_list.size() > 10)
  {
    s_hashrate_summ -= s_hashrate_avg_list.front();
    s_hashrate_avg_list.pop_front();
  }

  ++s_hashrate_recalc;
  if (s_hashrate_recalc == 0)
  {
    s_hashrate_summ = 0.0;
    for (auto itt = s_hashrate_avg_list.begin(); itt != s_hashrate_avg_list.end(); ++itt)
      s_hashrate_summ += *itt;
  }

  double avg_hashrate = s_hashrate_summ / (double)s_hashrate_avg_list.size();
  if (avg_hashrate < 0.0)
    avg_hashrate = 0.0;

  if (s_skip_first > 0)
  {
    s_skip_first--;
  } else
  {
    if (avg_hashrate > s_top_hashrate)
    {
      s_top_hashrate = avg_hashrate;
      if (avg_hashrate > 999.9)
        s_hashrate_scale = HashRateScale_9MH;
      else if (avg_hashrate > 99.9)
        s_hashrate_scale = HashRateScale_999KH;
    }
  }

  switch (s_hashrate_scale)
  {
    case HashRateScale_99KH:
      return String(avg_hashrate, 2);
    case HashRateScale_999KH:
      return String(avg_hashrate, 1);
    default:
      return String((int)avg_hashrate );
  }
}

mining_data getMiningData(unsigned long mElapsed)
{
  mining_data data;

  char best_diff_string[16] = {0};
  suffix_string(best_diff, best_diff_string, 16, 0);

  char timeMining[32] = {0};
  uint64_t tm = upTime;
  int secs = tm % 60;
  tm /= 60;
  int mins = tm % 60;
  tm /= 60;
  int hours = tm % 24;
  const auto days = static_cast<unsigned long long>(tm / 24);
  snprintf(timeMining, sizeof(timeMining), "%llu  %02d:%02d:%02d", days, hours, mins, secs);

  data.completedShares = shares;
  data.totalMHashes = Mhashes;
  data.totalKHashes = totalKHashes;
  data.currentHashRate = getCurrentHashRate(mElapsed);
  data.templates = templates;
  data.bestDiff = best_diff_string;
  data.timeMining = timeMining;
  data.valids = valids;
  data.temp = String(temperatureRead(), 0);
  data.currentTime = getTime();

  return data;
}

clock_data getClockData(unsigned long mElapsed)
{
  clock_data data;

  data.completedShares = shares;
  data.totalKHashes = totalKHashes;
  data.currentHashRate = getCurrentHashRate(mElapsed);
  const auto snapshot = currentSnapshot();
  data.btcPrice = displayPrice(snapshot);
  data.blockHeight = snapshot.height ? String(snapshot.height) : "--";
  data.currentTime = getTime();
  data.currentDate = getDate();

  return data;
}

clock_data_t getClockData_t(unsigned long mElapsed)
{
  clock_data_t data;

  data.valids = valids;
  data.currentHashRate = getCurrentHashRate(mElapsed);
  tm local{};
  localClock(local);
  data.currentHours = local.tm_hour;
  data.currentMinutes = local.tm_min;
  data.currentSeconds = local.tm_sec;

  return data;
}

coin_data getCoinData(unsigned long mElapsed)
{
  coin_data data;

  const auto snapshot = currentSnapshot();
  data.completedShares = shares;
  data.totalKHashes = totalKHashes;
  data.currentHashRate = getCurrentHashRate(mElapsed);
  data.btcPrice = displayPrice(snapshot);
  data.currentTime = getTime();
#ifdef NERDMINER_T_HMI
  data.hourFee = displayFee(snapshot.hourFee);
  data.fastestFee = displayFee(snapshot.fastestFee);
  data.economyFee = displayFee(snapshot.economyFee);
  data.minimumFee = displayFee(snapshot.minimumFee);
#endif
  data.halfHourFee = displayFee(snapshot.halfHourFee);
  if (data.halfHourFee != "--") data.halfHourFee += " sat/vB";
  data.netwrokDifficulty = "--";
  if (std::isfinite(snapshot.difficulty)) {
      char diff[24];
      suffix_string(snapshot.difficulty, diff, sizeof(diff), 0);
      data.netwrokDifficulty = diff;
  }
  // Legacy screen artwork supplies the EH/s label.
  data.globalHashRate = std::isfinite(snapshot.hashrate) ? String(snapshot.hashrate / 1e18, 4) : "--";
  data.blockHeight = snapshot.height ? String(snapshot.height) : "--";
  data.progressPercent = 0;
  data.remainingBlocks = "--";
  if (snapshot.blocksLeft >= 0) {
      data.progressPercent = 100.0f * (xbt::halvingInterval - snapshot.blocksLeft) / xbt::halvingInterval;
      data.remainingBlocks = String(snapshot.blocksLeft) + " BLOCKS";
  }
  return data;
}

// xbt.live publishes network pool shares, but no per-wallet worker statistics.
String getPoolAPIUrl(void) {
    return "";
}

pool_data getPoolData(void) {
    mPoolUpdate = millis();
    return {-1, "--", "--"};
}
