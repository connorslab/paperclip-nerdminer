#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include "wManager.h"
#include "monitor.h"
#include "mining.h"
#include "drivers/displays/display.h"
#include "drivers/storage/SDCard.h"
#include "drivers/storage/nvMemory.h"
#include "drivers/storage/storage.h"

TSettings Settings;
nvMemory nvMem;
extern SDCard SDCrd;
extern monitor_data mMonitor;

static bool saved;
static bool validPoolSettings() {
    return Settings.BtcWallet[0] && Settings.PoolAddress.length() &&
           Settings.PoolAddress.indexOf('/') < 0 && Settings.PoolAddress.indexOf(' ') < 0 &&
           Settings.PoolPort > 0 && Settings.PoolPort <= 65535;
}

void reset_configuration() {
    nvMem.deleteConfig();
    resetStat();
    WiFiManager wm;
    wm.resetSettings();
    ESP.restart();
}

void init_WifiManager() {
    WiFi.mode(WIFI_STA);
    bool configured = nvMem.loadConfig(&Settings);
    if (!configured && SDCrd.loadConfigFile(&Settings) && validPoolSettings()) {
        configured = nvMem.saveConfig(&Settings);
    }
    SDCrd.terminate();

    bool openSetup = !configured || !validPoolSettings();
#ifdef PIN_BUTTON_2
    openSetup |= !digitalRead(PIN_BUTTON_2);
#endif
    WiFiManager wm;
    wm.setTitle("Paperclip XBT Miner");
    wm.setCustomHeadElement("<style>body{background:#101d30;color:#ecf2fa;font-family:sans-serif}button,input[type=submit]{background:#fb6b2c;color:#101d30}a{color:#ff965a}input,select{background:#1c2c41;color:#fff}</style>");
    wm.setAPCallback([](WiFiManager*) { drawSetupScreen(); });
    wm.setSaveParamsCallback([] { saved = true; });
    wm.setConnectTimeout(40);

    char port[6], zone[5];
    snprintf(port, sizeof(port), "%d", Settings.PoolPort);
    snprintf(zone, sizeof(zone), "%d", Settings.Timezone);
    WiFiManagerParameter host("pool", "XBT Stratum host", Settings.PoolAddress.c_str(), 80);
    WiFiManagerParameter endpoint("port", "Stratum port", port, 5);
    WiFiManagerParameter wallet("wallet", "Your XBT payout address (optional .worker suffix)", Settings.BtcWallet, sizeof(Settings.BtcWallet)-1);
    WiFiManagerParameter password("poolpass", "Pool password", Settings.PoolPassword, sizeof(Settings.PoolPassword)-1);
    WiFiManagerParameter timezone("timezone", "UTC offset in hours", zone, 3);
    // WiFiManager reads custom attributes when it renders the portal.
    WiFiManagerParameter saveStats("savestats", "Save mining statistics", "T", 1,
        Settings.saveStats ? "type=\"checkbox\" checked" : "type=\"checkbox\"", WFM_LABEL_AFTER);
    wm.addParameter(&host);
    wm.addParameter(&endpoint);
    wm.addParameter(&wallet);
    wm.addParameter(&password);
    wm.addParameter(&timezone);
    wm.addParameter(&saveStats);
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
    char level[4];
    snprintf(level, sizeof(level), "%d", Settings.Brightness);
    WiFiManagerParameter brightness("brightness", "Screen brightness (0-255)", level, 3);
    WiFiManagerParameter inverted("invert", "Invert display colors", "T", 1,
        Settings.invertColors ? "type=\"checkbox\" checked" : "type=\"checkbox\"", WFM_LABEL_AFTER);
    wm.addParameter(&brightness);
    wm.addParameter(&inverted);
#endif
    mMonitor.NerdStatus = NM_Connecting;
    for (;;) {
        saved = false;
        bool connected = openSetup ? wm.startConfigPortal(DEFAULT_SSID, DEFAULT_WIFIPW)
                                   : wm.autoConnect(DEFAULT_SSID, DEFAULT_WIFIPW);
        if (saved) {
            Settings.PoolAddress = host.getValue();
            Settings.PoolAddress.trim();
            Settings.PoolPort = atoi(endpoint.getValue());
            String account = wallet.getValue();
            account.trim();
            account.toCharArray(Settings.BtcWallet, sizeof(Settings.BtcWallet));
            strlcpy(Settings.PoolPassword, password.getValue(), sizeof(Settings.PoolPassword));
            Settings.Timezone = constrain(atoi(timezone.getValue()), -12, 14);
            Settings.saveStats = !strcmp(saveStats.getValue(), "T");
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
            Settings.Brightness = constrain(atoi(brightness.getValue()), 0, 255);
            Settings.invertColors = !strcmp(inverted.getValue(), "T");
#endif
            if (validPoolSettings()) nvMem.saveConfig(&Settings);
        }
        if (connected && validPoolSettings()) break;
        openSetup = true;
    }
    WiFi.setAutoReconnect(true);
}

void wifiManagerProcess() {
    static wl_status_t previous = WL_NO_SHIELD;
    wl_status_t status = WiFi.status();
    if (status != previous) {
        Serial.printf("Wi-Fi status: %d\n", status);
        previous = status;
    }
}
