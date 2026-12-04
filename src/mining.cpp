#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <algorithm>
#include <mutex>
#include "mining.h"
#include "stratum.h"
#include "monitor.h"
#include "drivers/displays/display.h"
#include "drivers/storage/storage.h"

extern TSettings Settings;
monitor_data mMonitor;
// These display globals are all published by runMonitor from a single snapshot.
uint32_t templates, hashes, Mhashes, totalKHashes, elapsedKHs, shares, valids;
uint64_t upTime;
double best_diff;

namespace {
struct Counters {
    uint64_t hashes = 0, seconds = 0;
    uint32_t jobs = 0, accepted = 0;
    double best = 0;
};
Counters totals;
bool hashing = false;
std::mutex statsMutex;
Preferences statsStore;
bool storeOpen = false;
const uint32_t saveIntervals[] = {300, 900, 1800, 3600, 10800, 21600, 43200};

bool sendFrame(WiFiClient &client, const char *buf, size_t len)
{
    return len && client.write(reinterpret_cast<const uint8_t *>(buf), len) == len;
}

void serve(WiFiClient &client)
{
    // Fresh search origin even if a restarted gateway reuses its session prefix.
    const uint64_t extra2 = (uint64_t(esp_random()) << 32) | esp_random();
    xbt::Session session(extra2, esp_random());
    xbt::Lines lines;
    char out[768];
    const char *user = Settings.BtcWallet;
    if (!sendFrame(client, out, session.subscribe(out, sizeof(out))) ||
        !sendFrame(client, out, session.authorize(user, Settings.PoolPassword, out, sizeof(out))))
        return;

    uint32_t connectedAt = millis(), lastJob = connectedAt, submittedAt = 0;
    xbt::Hash best;
    best.fill(0xff);
    while (WiFi.status() == WL_CONNECTED && (client.available() || client.connected())) {
        // Bound each turn, including when several frames arrive in one TCP read.
        uint8_t buf[512];
        int available = client.available();
        if (available > 0) {
            size_t size = std::min<size_t>(available, sizeof(buf));
            int n = client.read(buf, size);
            if (n <= 0) return;
            for (int i = 0; i < n; ++i) {
                auto event = lines.push(static_cast<char>(buf[i]), session);
                if (event == xbt::Event::Disconnect) {
                    Serial.println("[XBT] Invalid pool frame, settings or authorization");
                    return;
                }
                if (event == xbt::Event::JobReceived) {
                    lastJob = millis();
                    std::lock_guard<std::mutex> guard(statsMutex);
                    ++totals.jobs;
                }
                if (event == xbt::Event::Accepted) {
                    Serial.println("[XBT] Share accepted");
                    std::lock_guard<std::mutex> guard(statsMutex);
                    ++totals.accepted;
                }
                if (event == xbt::Event::Rejected) Serial.println("[XBT] Share rejected");
            }
        }

        uint32_t now = millis();
        if ((!session.ready() && now - connectedAt >= 30000) ||
            now - lastJob >= 180000 ||
            (session.awaitingShare() && now - submittedAt >= 30000)) return;
        if (session.ready() && !session.awaitingShare() && !client.available()) {
            // One owner advances the nonce and submits the matching immutable fields.
            // Recheck the socket between batches, including on single-core boards.
            xbt::Share share;
            bool found;
            xbt::Hash previous = best;
            unsigned count = session.search.scan(128, best, share, found);
            {
                std::lock_guard<std::mutex> guard(statsMutex);
                hashing = true;
                totals.hashes += count;
                if (best < previous) totals.best = std::max(totals.best, xbt::hashDifficulty(best));
            }
            if (found) {
                if (!sendFrame(client, out, session.submit(user, share, out, sizeof(out)))) return;
                submittedAt = millis();
            }
        }
        vTaskDelay(1);
    }
}
} // namespace

void runStratumWorker(void *)
{
    for (;;) {
        if (WiFi.status() == WL_CONNECTED && Settings.BtcWallet[0]) {
            WiFiClient client;
            if (client.connect(Settings.PoolAddress.c_str(), Settings.PoolPort, 5000)) {
                Serial.printf("[XBT] Connected to %s:%d\n", Settings.PoolAddress.c_str(), Settings.PoolPort);
                serve(client);
                client.stop();
                std::lock_guard<std::mutex> guard(statsMutex);
                hashing = false;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

void initMiningStats()
{
    if (!Settings.saveStats) return;
    std::lock_guard<std::mutex> guard(statsMutex);
    storeOpen = statsStore.begin("xbt-mining", false);
    if (storeOpen && statsStore.getBytesLength("counters-v1") == sizeof(Counters)) {
        Counters saved{};
        if (statsStore.getBytes("counters-v1", &saved, sizeof(saved)) == sizeof(saved))
            totals = saved;
    }
}

void resetStat()
{
    std::lock_guard<std::mutex> guard(statsMutex);
    totals = Counters{};
    if (!storeOpen) storeOpen = statsStore.begin("xbt-mining", false);
    if (storeOpen) statsStore.clear();
}

void runMonitor(void *)
{
    resetToFirstScreen();
    uint32_t last = millis(), remainder = 0, sinceSave = 0;
    unsigned interval = 0;
    unsigned long frame = 0;
    {
        std::lock_guard<std::mutex> guard(statsMutex);
        totalKHashes = totals.hashes / 1000;
    }
    for (;;) {
        uint32_t now = millis();
        uint32_t elapsed = now - last;
        if (elapsed >= 1000) {
            last = now;
            uint64_t accumulated = static_cast<uint64_t>(remainder) + elapsed;
            uint32_t seconds = accumulated / 1000;
            remainder = accumulated % 1000;
            sinceSave += seconds;
            {
                std::lock_guard<std::mutex> guard(statsMutex);
                totals.seconds += seconds;
                uint32_t kh = totals.hashes / 1000;
                elapsedKHs = kh - totalKHashes;
                totalKHashes = kh;
                hashes = totals.hashes % 1000000;
                Mhashes = totals.hashes / 1000000;
                shares = totals.accepted;
                templates = totals.jobs;
                best_diff = totals.best;
                upTime = totals.seconds;
                mMonitor.NerdStatus = hashing ? NM_hashing : NM_Connecting;
                if (Settings.saveStats && storeOpen && sinceSave >= saveIntervals[interval]) {
                    statsStore.putBytes("counters-v1", &totals, sizeof(totals));
                    sinceSave = 0;
                    if (interval + 1 < sizeof(saveIntervals) / sizeof(saveIntervals[0])) ++interval;
                }
            }
            drawCurrentScreen(elapsed);
        }
        animateCurrentScreen(frame);
        doLedStuff(frame++);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
