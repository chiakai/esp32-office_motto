"""Run Phase 2 serial diagnostics on an explicitly selected board."""
import re
import statistics
import sys
import time
import serial

samples = {k: [] for k in '123'}
with serial.Serial(sys.argv[1], 115200, timeout=.25, write_timeout=1) as port:
    def wait_for(pattern, seconds=6):
        deadline = time.monotonic()+seconds
        while time.monotonic()<deadline:
            line = port.readline(512).decode('ascii', 'replace').strip()
            if not line:
                continue
            print(line, flush=True)
            if "ERROR" in line:
                raise RuntimeError(line)
            match = re.search(pattern,line)
            if match:
                return match
        raise TimeoutError(pattern)

    port.reset_input_buffer()
    port.write(b'?')
    wait_for(r'POC 0\.[23]\.0 stage=ready')
    wait_for('boot measure_us')
    try:
        for key in '123'*10:
            port.write(key.encode())
            result = wait_for('FRAME '+key+r' us=(\d+)')
            samples[key].append(int(result[1]))
        port.write(b'3'*24)
        wait_for('BUSY rejected=')
        time.sleep(1.5)
    finally:
        port.write(b't?')
        wait_for('FRAME t ')
        wait_for('boot measure_us')
    for key,values in samples.items():
        print(key, 'median_us',statistics.median(values),'max_us',max(values))
    if any(max(v)>500000 for v in samples.values()):
        raise SystemExit('Render exceeded 500 ms')
