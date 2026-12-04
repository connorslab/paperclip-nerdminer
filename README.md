# Paperclip XBT NerdMiner

Mine Bitcoin BLAKE2b (XBT) on an ESP32 with [Paperclip Pool](https://pool.paperclip-xbt.xyz/). On the classic 2.8-inch Cheap Yellow Display (CYD), the mining screen shows the board’s hashrate, accepted shares, best difficulty, and the XBT/USD price from [xbt.live](https://xbt.live/).

![CYD mining screen showing local hashrate and XBT/USD](docs/screenshots/cyd-mining.png)

The preview uses sample values rendered at the CYD’s native 320 × 240 resolution. Tap the left or right half of the screen to change pages. [View all seven screens](tools/display-preview/README.md).

## Flash your board

1. Choose your board below and download its **factory** image from the [firmware release](https://github.com/connorslab/paperclip-nerdminer/releases/latest). The classic and two-USB CYDs have separate builds.
2. Connect the board over USB. Use esptool to write the factory image at address `0x0`. Substitute your serial port and the filename for your board. The release includes a `SHA256SUMS` file for verifying downloads.

| Board | PlatformIO environment |
| --- | --- |
| Classic 2.8-inch CYD, 320 × 240 | `ESP32-2432S028R` |
| Two-USB 2.8-inch CYD | `ESP32_2432S028_2USB` |
| LilyGO T-Display-S3, 320 × 170 | `NerdminerV2` |
| Classic ESP32 DevKit, headless | `ESP32-devKitv1` |
| ESP32-C3 Super Mini, headless | `ESP32-C3-super-mini` |

Example for the classic CYD with esptool 4.x on Windows (on Linux, use a port such as `/dev/ttyUSB0`).

```sh
esptool.py --port COM5 write_flash 0x0 paperclip-xbt-ESP32-2432S028R-factory.bin
```

## Connect to the pool

1. Restart the board and join its **Paperclip-XBT** Wi-Fi network. The setup password is `MineYourCoins`.
2. Open `http://192.168.4.1`, choose your 2.4 GHz Wi-Fi network, and enter its password.
3. Enter your **public XBT payout address**. To name the worker, append a suffix such as `.desk`. The default host is `pool.paperclip-xbt.xyz`, port `3333`, with pool password `x`. Save the settings.
4. Check the display or the 115200-baud serial monitor for pool jobs and local hashrate.

The miner supports the pool’s Sia-format Stratum V1 jobs. Paperclip’s public endpoint also serves ASICs. At share difficulty 16,384, an accepted share takes about 70 trillion hashes on average. An ESP32 can show a steady local hashrate and zero accepted shares for a long time. [Pool connection guide](https://pool.paperclip-xbt.xyz/connect/).

## Price and chain data

The display refreshes the [xbt.live snapshot](https://xbt.live/api/snapshot) over HTTPS once a minute. It shows `--` when a quote is unavailable or more than two minutes old. Mining continues independently of the price feed.

## Build and verify

```sh
git clone https://github.com/connorslab/paperclip-nerdminer.git
cd paperclip-nerdminer
python -m pip install platformio==6.1.19
pio run -e ESP32-2432S028R
```

PlatformIO writes the images to `firmware/ESP32-2432S028R/`. To flash directly, run `pio run -e ESP32-2432S028R -t upload`. Substitute another environment from the table for a different board.

All five release targets compiled for v0.1.0. The mining tests replay captured pool jobs and known XBT mainnet blocks. The factory images were checked against each board’s upload layout. Physical-board testing and a live accepted share are still unverified. [Gateway replay test](tests/run_xbt_gateway.py) · [Mainnet block test](test/mainnet_replay.cpp).

## Credits and license

Based on [BitMaker-hub/NerdMiner_v2](https://github.com/BitMaker-hub/NerdMiner_v2/tree/2175ca638af77311bf6db6d81c21b5a6284209d0). The [MIT license](LICENSE) and upstream Git history are retained. The BLAKE2b implementation credits Samuel Neves in [xbt_work.cpp](src/xbt_work.cpp).
