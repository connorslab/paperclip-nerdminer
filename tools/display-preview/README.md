# Classic CYD framebuffer captures

The default target is the **ESP32-2432S028R**, the classic 2.8-inch CYD with an ILI9341 panel. These PNGs capture the firmware's landscape output at **320 × 240 pixels**. The boot version and setup credentials come from the firmware. All mining, clock, work and market telemetry is **simulated**.

| CYD screen | Capture inputs |
| --- | --- |
| [Boot](../../docs/screenshots/cyd-boot.png) | Paperclip mark and build version |
| [Wi-Fi setup](../../docs/screenshots/cyd-setup.png) | Firmware defaults for the access-point name and password |
| [Mining](../../docs/screenshots/cyd-mining.png) | 4.82 kH/s, cached XBT/USD quote of $124.59, 0 accepted shares, best difficulty 3.71 against a public pool share difficulty of 16,384 |
| [Clock](../../docs/screenshots/cyd-clock.png) | 14:32, uptime of 20 days and 57 minutes 16 seconds, chip temperature 46 °C |
| [Network](../../docs/screenshots/cyd-network.png) | 0.0446 EH/s, difficulty 27.92E, block 984823, 30-minute fee 1.5 sat/vB, 65177 blocks to halving |
| [XBT price](../../docs/screenshots/cyd-price.png) | $124.59 per XBT, block 984823, local time 14:32 |
| [Work](../../docs/screenshots/cyd-work.png) | 3148 pool jobs, 8345 MH, 0 accepted shares and the same uptime as the clock |

The network and price examples use the snapshot values from `test/xbt_snapshot_test.cpp`. Each PNG carries a description identifying the board, screen and simulated inputs.

## Reproduce

Run from the firmware repository root. Capture requires Python 3.8+, Pillow and a C++17 compiler. On Ubuntu or WSL, the packages are `g++ python3 python3-pil`.

```sh
python3 tools/display-preview/capture.py
```

From Windows PowerShell with Ubuntu installed in WSL, run the same script.

```powershell
wsl -d Ubuntu-24.04 --exec python3 tools/display-preview/capture.py
```

If the Ubuntu linker reports missing shared `libm.so.6` or `libmvec.so.1` and the static development libraries are installed, the same capture can link statically.

```powershell
wsl -d Ubuntu-24.04 --exec env LDFLAGS=-static python3 tools/display-preview/capture.py
```

CYD captures go to `docs/screenshots/`. The optional `--board lilygo-s3` target writes three 320 × 170 captures to `tools/display-preview/output/lilygo-s3/`. Use `--output <directory>` to override the destination and `--cxx clang++` to select another compiler. The build and raw frames use a temporary directory.

To inspect quote layout, pass `--quote-case missing` or `--quote-case wide`. Both Mining and Price receive the same formatted monitor value. These cases write to `tools/display-preview/output/<board>/<case>/`.

## Pixel source

The default build compiles `src/drivers/displays/display.cpp` and `esp23_2432s028r.cpp` with the `env:ESP32-2432S028R` build flags in `platformio.ini`. The harness initializes that driver, calls the normal boot and setup functions, then advances through its five cyclic screens. The firmware draws the fonts, logo and layout and transfers the result to `TFT_eSPI::pushImage` in RGB565 scanline bands.

The host panel records those transfers at their destination coordinates, applies the selected byte order and color inversion, and checks that each screen covers the entire panel. The standard CYD capture uses rotation 1 and the firmware default of inversion off. RGB565 channels are expanded to 8-bit RGB for lossless PNG encoding. The capture runs offline using default settings and idle touch input.
