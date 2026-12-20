"""Export full-resolution PNGs from the host renderer's RGB565 previews."""
import argparse
from pathlib import Path
import struct
import zlib

root = Path(__file__).resolve().parents[1]
samples = (25, 24, 20, 17, 13, 10, 8, 1)


def chunk(kind, body):
    return (struct.pack('>I', len(body)) + kind + body
            + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff))


def export(name, path):
    source = root / 'test/.build' / (name + '.ppm')
    data = source.read_bytes()
    header = b'P6\n320 170\n255\n'
    if not data.startswith(header) or len(data) != len(header) + 320 * 170 * 3:
        raise ValueError(f'Invalid 320x170 preview: {source}')
    pixels = data[len(header):]
    rows = b''.join(b'\0' + pixels[y*960:(y+1)*960] for y in range(170))
    png = (b'\x89PNG\r\n\x1a\n'
           + chunk(b'IHDR', struct.pack('>IIBBBBB', 320, 170, 8, 2, 0, 0, 0))
           + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))
    target = root / 'docs' / path
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(png)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--startup', action='store_true')
    group.add_argument('--samples', action='store_true')
    args = parser.parse_args()
    if args.samples:
        for number in samples:
            export(f'motto-{number}', f'previews/motto-{number}.png')
    elif args.startup:
        export('startup', 'startup.png')
    else:
        export('preview', 'poc-preview.png')
