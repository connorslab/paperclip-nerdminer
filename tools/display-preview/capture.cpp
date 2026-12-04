#include "TFT_eSPI.h"
#include "drivers/displays/display.h"
#include "monitor.h"
#include <iterator>
#include <stdexcept>

#ifdef ESP32_2432S028R
#include "drivers/storage/nvMemory.h"

// Start with the same settings as a fresh board with no saved configuration.
nvMemory::nvMemory() = default;
nvMemory::~nvMemory() = default;
bool nvMemory::loadConfig(TSettings *) { return false; }
nvMemory nvMem;
TSettings Settings;
monitor_data mMonitor{};
#endif

namespace {
String fixtureQuote;
}

String getCachedXbtPrice() {
    return fixtureQuote;
}

// The firmware's screen adapter consumes these exactly as it consumes monitor data.
mining_data getMiningData(unsigned long) {
    mining_data data{};
    data.currentHashRate = "4.82";
    data.completedShares = "0"; // Public pool share difficulty is 16384.
    data.bestDiff = "3.71";
    data.totalMHashes = "8345";
    data.templates = "3148";
    data.timeMining = "20  00:57:16";
    data.currentTime = "14:32";
    data.temp = "46";
    return data;
}

coin_data getCoinData(unsigned long) {
    coin_data data{};
    data.btcPrice = getCachedXbtPrice();
    data.blockHeight = "984823";
    data.currentTime = "14:32";
    data.globalHashRate = "0.0446";
    data.netwrokDifficulty = "27.92E";
    data.halfHourFee = "1.5 sat/vB";
    data.remainingBlocks = "65177 BLOCKS";
    return data;
}

int main(int argc, char **argv) {
    if (argc != 2) throw std::runtime_error("Expected one formatted XBT/USD fixture");
    fixtureQuote = argv[1];
    initDisplay();
    drawLoadingScreen();
    savePanelRgb("boot.rgb");
    drawSetupScreen();
    savePanelRgb("setup.rgb");

    constexpr unsigned long elapsedMs = 1000;
    const char *pages[] = {"mining.rgb", "clock.rgb", "network.rgb", "price.rgb", "work.rgb"};
    if (currentDisplayDriver->num_cyclic_screens != static_cast<int>(std::size(pages))) {
        throw std::runtime_error("Update capture page names for the current display cycle");
    }
    resetToFirstScreen();
    for (const char *filename : pages) {
        drawCurrentScreen(elapsedMs);
        savePanelRgb(filename);
        switchToNextScreen();
    }
}
