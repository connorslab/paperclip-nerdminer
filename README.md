# Paperclip XBT NerdMiner

ESP32 firmware for mining Bitcoin BLAKE2b (XBT) on Paperclip Pool. The miner works on the pool's Sia-format BLAKE2b jobs over Stratum V1. On supported displays, the navy and orange dashboard shows local mining activity and the XBT/USD price from [xbt.live](https://xbt.live/).

## Display preview

| Wi-Fi setup | Mining | XBT/USD price |
| --- | --- | --- |
| ![Wi-Fi setup](docs/screenshots/cyd-setup.png) | ![Mining dashboard](docs/screenshots/cyd-mining.png) | ![XBT price](docs/screenshots/cyd-price.png) |

The reference board is the 2.8-inch ESP32-2432S028R Cheap Yellow Display (CYD). These native 320 × 240 landscape captures use its firmware display driver with sample telemetry. The mining screen shows local hashrate and the XBT/USD quote in its upper-right corner. Tap the right or left half of the touchscreen to cycle through pages. [Reproduce the captures](tools/display-preview/README.md).

## Install

Choose the image that matches the board. The USB connector alone doesn't identify the model.

| PlatformIO environment | Hardware |
| --- | --- |
| `ESP32-2432S028R` | Classic 2.8-inch CYD, 320 × 240 landscape |
| `ESP32_2432S028_2USB` | Two-USB 2.8-inch CYD variant |
| `NerdminerV2` | Original LilyGO T-Display-S3 NerdMiner with 320 × 170 LCD |
| `ESP32-devKitv1` | Classic ESP32 DevKit, headless |
| `ESP32-C3-super-mini` | ESP32-C3 Super Mini, headless |

The [private releases](https://github.com/connorslab/paperclip-nerdminer/releases) include a factory image for each listed environment. A factory image contains the bootloader, partition table, boot selection data and application. For a first install, flash the matching `*-factory.bin` at address `0x0` using Espressif's esptool. With esptool 4.x, for example:

```sh
esptool.py --port /dev/ttyACM0 write_flash 0x0 paperclip-xbt-ESP32-2432S028R-factory.bin
```

Use the serial port shown by your system. On Windows it will usually be a name such as `COM5`. You can also build and flash directly with PlatformIO:

```sh
python -m pip install platformio==6.1.19
pio run -e ESP32-2432S028R -t upload
pio device monitor --baud 115200
```

## Connect a miner

1. Power on the miner. Join the **Paperclip-XBT** Wi-Fi network using the setup password **MineYourCoins**.
2. Open `http://192.168.4.1` if the setup portal doesn't appear. Select your 2.4 GHz Wi-Fi network and enter its password.
3. Enter **your own XBT payout address**. You can append a worker name, for example `<your-address>.desk`. The default Stratum host is `pool.paperclip-xbt.xyz`, port `3333`, pool password `x`. Save the settings.
4. Use the serial monitor or the device display to check for incoming jobs and local hashrate. Once a share is accepted, you can look up the payout address on the [pool dashboard](https://pool.paperclip-xbt.xyz/).

The fork keeps pool settings in `/paperclip-xbt.json`, separate from the upstream BTC configuration. Never enter a seed phrase or private key. The device only needs the public payout address.

### What to expect at ESP32 speeds

Hashrate measures work done by the ESP32. Accepted shares count only work that meets the pool's assigned difficulty. The public endpoint serves ASIC miners and can take a very long time to credit a share from an ESP32. For example, at a difficulty of 16,384, the mean work per share is about 70 trillion hashes. Mining and receiving new jobs can be working correctly while the share counter reads zero.

### Price and chain data

The miner reads the [xbt.live snapshot](https://xbt.live/api/snapshot) over HTTPS. A background task refreshes the quote once a minute. The display shows `--` while waiting for a valid quote, after a failed request, or when the source is more than two minutes old. The board needs an accurate clock to verify the server's certificate. Price-feed outages do not change the mining target or pool connection.

## Build from source

```sh
git clone https://github.com/connorslab/paperclip-nerdminer.git
cd paperclip-nerdminer
python -m pip install platformio==6.1.19
pio run -e ESP32-2432S028R
```

Find the images under `firmware/ESP32-2432S028R/`. Use the factory image to install, or `pio run -e <environment> -t upload` for a board-aware upload. Board definitions and hardware-specific dependencies are in `platformio.ini`.

## Origins

This private derivative retains the Git history and [MIT license](LICENSE) of [BitMaker-hub/NerdMiner_v2](https://github.com/BitMaker-hub/NerdMiner_v2), based on upstream commit `2175ca638af77311bf6db6d81c21b5a6284209d0`. Paperclip's Stratum gateway prepares the chain-specific header commitments. The ESP32 assembles the pool work, searches nonces locally and returns qualifying shares.
