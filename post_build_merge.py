"""Build a flash-at-zero image using the same inputs as PlatformIO upload."""
from pathlib import Path
import shutil

Import("env")


def make_images(source, target, env):
    app = Path(target[0].get_abspath())
    board = env.subst("$PIOENV")
    out = Path(env.subst("$PROJECT_DIR")) / "firmware" / board
    out.mkdir(parents=True, exist_ok=True)

    def address(value):
        return int(env.subst(str(value)), 0)

    parts = [(address(offset), Path(env.subst(str(path))))
             for offset, path in env["FLASH_EXTRA_IMAGES"]]
    parts.append((address("$ESP32_APP_OFFSET"), app))
    factory = out / f"paperclip-xbt-{board}-factory.bin"
    with factory.open("wb") as merged:
        for offset, path in sorted(parts):
            gap = offset - merged.tell()
            if gap < 0:
                raise ValueError(f"Overlapping flash image at {offset:#x}: {path}")
            merged.write(b"\xff" * gap)
            with path.open("rb") as image:
                shutil.copyfileobj(image, merged)
    shutil.copyfile(app, out / f"paperclip-xbt-{board}-app.bin")


env.AddPostAction("$BUILD_DIR/firmware.bin", make_images)
