"""Read Phase 1 diagnostics over USB without toggling boot/reset lines."""
import argparse
import time
import serial

parser = argparse.ArgumentParser()
parser.add_argument("port")
args = parser.parse_args()
connection = serial.Serial(None, 115200, timeout=0.25, write_timeout=1)
connection.dtr = False
connection.rts = False
connection.port = args.port
with connection as port:
    deadline = time.monotonic() + 15
    next_query = 0
    while time.monotonic() < deadline:
        if time.monotonic() >= next_query:
            port.write(b"?")
            next_query = time.monotonic() + 3
        line = port.readline(512).decode("ascii", errors="replace").strip()
        if line.startswith(("POC ", "boot ", "ERROR:", "***ERROR***", "Guru Meditation", "Backtrace:", "rst:")):
            print(line, flush=True)
        if line.startswith("boot measure_us="):
            break
    else:
        raise SystemExit("No completed boot measurement within 15 s")
