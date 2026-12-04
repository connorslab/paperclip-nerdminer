#pragma once

#include "displayDriver.h"
#include "paperclipUi.h"
#include "monitor.h"
#include "version.h"
#include "drivers/storage/storage.h"

namespace paperclip {

// Fetch telemetry once per refresh. Each String owns its text until present returns.
template<void (*present)(Page, const Values &)>
struct Screens {
    static void boot() {
        Values v;
        v.version = CURRENT_VERSION;
        present(Page::Boot, v);
    }

    static void setup() {
        Values v;
        v.ssid = DEFAULT_SSID;
        v.password = DEFAULT_WIFIPW;
        present(Page::Setup, v);
    }

    template<Page page>
    static void show(unsigned long elapsed) {
        Values v;
        if (page == Page::Network || page == Page::Price || page == Page::Fees) {
            const coin_data data = getCoinData(elapsed);
            v.price = data.btcPrice.c_str(); // Monitor contract: formatted XBT/USD.
            v.height = data.blockHeight.c_str();
            v.time = data.currentTime.c_str();
            v.networkRate = data.globalHashRate.c_str();
            v.difficulty = data.netwrokDifficulty.c_str();
            v.fee = data.halfHourFee.c_str();
            v.remaining = data.remainingBlocks.c_str();
#ifdef NERDMINER_T_HMI
            v.fastFee = data.fastestFee.c_str();
            v.hourFee = data.hourFee.c_str();
            v.economyFee = data.economyFee.c_str();
            v.minimumFee = data.minimumFee.c_str();
#endif
            present(page, v);
        } else {
            const mining_data data = getMiningData(elapsed);
            v.rate = data.currentHashRate.c_str();
            v.shares = data.completedShares.c_str();
            v.best = data.bestDiff.c_str();
            v.templates = data.templates.c_str();
            v.megahashes = data.totalMHashes.c_str();
            v.time = data.currentTime.c_str();
            v.uptime = data.timeMining.c_str();
            v.temperature = data.temp.c_str();
            present(page, v);
        }
    }

    static DisplayDriver driver(DriverInitFunction init, AlternateFunction power,
                                AlternateFunction rotate, DoLedStuff frame, int w, int h) {
        static CyclicScreenFunction pages[] = {
            show<Page::Mining>, show<Page::Clock>, show<Page::Network>, show<Page::Price>, show<Page::Work>,
#ifdef NERDMINER_T_HMI
            show<Page::Fees>,
#endif
        };
        return {init, power, rotate, boot, setup, pages, idleFrame, frame,
                SCREENS_ARRAY_SIZE(pages), 0, w, h};
    }
    static void idleFrame(unsigned long) {}
};

} // namespace paperclip
