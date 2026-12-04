"""Compile the firmware protocol and PoW on the host and replay the Paperclip vectors."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--arduinojson", type=Path, help="ArduinoJson 6.x src directory")
    parser.add_argument("--cxx", default=os.environ.get("CXX", "c++"))
    args = parser.parse_args()
    includes = args.arduinojson or next(root.glob(".pio/libdeps/*/ArduinoJson/src"), None)
    if not includes or not (includes / "ArduinoJson.h").is_file():
        parser.error("pass --arduinojson pointing to the ArduinoJson 6.x src directory")
    with tempfile.TemporaryDirectory() as build:
        exe = Path(build) / ("xbt_gateway.exe" if os.name == "nt" else "xbt_gateway")
        subprocess.run([
            args.cxx, "-std=c++11", "-O2", "-Wall", "-Wextra", "-Werror",
            "-I", str(includes.resolve()), "-I", str(root / "src"),
            str(root / "src/xbt_work.cpp"), str(root / "src/stratum.cpp"),
            str(root / "tests/xbt_gateway.cpp"), "-o", str(exe),
        ], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    main()
