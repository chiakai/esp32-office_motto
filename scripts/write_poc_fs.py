"""Explicit recovery for interrupted Phase 1 uploadfs. Overwrites LittleFS."""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

parser = argparse.ArgumentParser()
parser.add_argument("port")
parser.add_argument("--overwrite-littlefs", action="store_true", required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
image = root / ".pio/build/poc/littlefs.bin"
base = 0x310000
step = 1024 * 1024
data = image.read_bytes()
if len(data) != 12 * step:
    raise SystemExit("Unexpected LittleFS size")
tool = [sys.executable, str(root / ".pio-core/packages/tool-esptoolpy/esptool.py"),
        "--chip", "esp32s3", "--port", args.port, "--baud", "460800"]
with TemporaryDirectory(dir=root / ".pio/build/poc") as folder:
    parts = []
    for offset in range(0, len(data), step):
        part = Path(folder) / f"{offset:x}.bin"
        part.write_bytes(data[offset:offset+step])
        parts.extend([hex(base + offset), str(part)])
    subprocess.run(tool + ["--after", "no_reset", "write_flash", *parts], check=True)
    subprocess.run(tool + ["verify_flash", hex(base), str(image)], check=True)
