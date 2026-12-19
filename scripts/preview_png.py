"""Convert the test renderer's PPM to a lossless PNG, using only stdlib."""
from pathlib import Path
import struct,zlib,sys
startup="--startup" in sys.argv
root=Path(__file__).resolve().parents[1]
data=(root/'test/.build'/('startup.ppm' if startup else 'preview.ppm')).read_bytes()
header=b'P6\n320 170\n255\n'
assert data.startswith(header)
pixels=data[len(header):]; assert len(pixels)==320*170*3
def chunk(kind,body):
    return struct.pack('>I',len(body))+kind+body+struct.pack('>I',zlib.crc32(kind+body)&0xffffffff)
rows=b''.join(b'\0'+pixels[y*960:(y+1)*960] for y in range(170))
out=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',320,170,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(rows))+chunk(b'IEND',b'')
(root/'docs'/('startup.png' if startup else 'poc-preview.png')).write_bytes(out)
