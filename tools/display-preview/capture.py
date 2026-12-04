"""Capture native firmware frames for the classic CYD or the LilyGo T-Display S3."""

import argparse
import configparser
import os
from pathlib import Path
import subprocess
import shlex
import tempfile

from PIL import Image, PngImagePlugin


HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
BOARDS = {
    "cyd": ("ESP32-2432S028R", "esp23_2432s028r.cpp", (320, 240)),
    "lilygo-s3": ("NerdminerV2", "tDisplayDriver.cpp", (320, 170)),
}
CYD_PAGES = ("boot", "setup", "mining", "clock", "network", "price", "work")
QUOTES = {"demo": "$124.59", "missing": "--", "wide": "$1234567890.12"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--board", choices=BOARDS, default="cyd")
    parser.add_argument("--quote-case", choices=QUOTES, default="demo")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    args = parser.parse_args()
    environment, driver, size = BOARDS[args.board]
    output = args.output
    if output is None:
        output = HERE / "output" / args.board
        if args.quote_case != "demo":
            output = output / args.quote_case
        elif args.board == "cyd":
            output = ROOT / "docs/screenshots"
    config = configparser.ConfigParser(interpolation=None, inline_comment_prefixes=(";",))
    config.read(ROOT / "platformio.ini", encoding="utf-8")
    flags = shlex.split(config[f"env:{environment}"]["build_flags"])
    pages = CYD_PAGES if args.board == "cyd" else ("setup", "mining", "price")

    with tempfile.TemporaryDirectory(prefix="nerdminer-display-") as temp:
        build = Path(temp)
        executable = build / ("capture.exe" if os.name == "nt" else "capture")
        subprocess.run([
            args.cxx, "-std=c++17", "-O2", "-Wall", "-Wextra",
            *flags, "-I", str(HERE / "host"), "-I", str(ROOT / "src"),
            "-I", str(ROOT / "lib/TFT_eSPI"), str(HERE / "capture.cpp"), str(HERE / "panel.cpp"),
            str(ROOT / "src/drivers/displays/display.cpp"),
            str(ROOT / "src/drivers/displays" / driver),
            *shlex.split(os.environ.get("LDFLAGS", "")),
            "-o", str(executable),
        ], check=True)
        subprocess.run([str(executable), QUOTES[args.quote_case]], cwd=build, check=True)

        output.mkdir(parents=True, exist_ok=True)
        for page in pages:
            raw = (build / f"{page}.rgb").read_bytes()
            if len(raw) != size[0] * size[1] * 3:
                raise ValueError(f"{page} framebuffer has {len(raw)} RGB bytes")
            image = Image.frombytes("RGB", size, raw)
            metadata = PngImagePlugin.PngInfo()
            metadata.add_text("Description", f"Paperclip XBT {environment} {page} "
                              "screen. Firmware renderer, host framebuffer, simulated inputs.")
            destination = output / f"{args.board}-{page}.png"
            with tempfile.NamedTemporaryFile(dir=output, delete=False) as staging:
                staged_path = Path(staging.name)
            try:
                image.save(staged_path, format="PNG", pnginfo=metadata)
                staged_path.replace(destination)
            finally:
                staged_path.unlink(missing_ok=True)
            print(f"{destination} ({image.width} x {image.height})")


if __name__ == "__main__":
    main()
