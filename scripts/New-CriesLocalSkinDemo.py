"""Generate a self-authored asymmetric UV diagnostic PNG and manifest; no game assets."""
import binascii
import hashlib
import json
from pathlib import Path
import struct
import sys
import zlib


def chunk(kind, data):
    return struct.pack('>I', len(data))+kind+data+struct.pack('>I', binascii.crc32(kind+data)&0xffffffff)


def generate(folder):
    folder.mkdir(parents=True, exist_ok=False)
    rows = bytearray()
    for y in range(256):
        rows.append(0)
        for x in range(256):
            if y < 128:
                rgb = (35+x//8, 130+y//4, 210+x//8)
            else:
                rgb = (210+x//8, 105+(y-128)//3, 45+x//8)
            if x % 32 < 2 or y % 32 < 2:
                rgb = (225, 235, 245)
            if 40 < x < 72:
                rgb = (40, 45, 55)
            if 185 < x < 205 and 30 < y < 100:
                rgb = (130, 245, 170)
            rows.extend((*rgb, 255))
    png = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', 256, 256, 8, 6, 0, 0, 0))+chunk(b'IDAT', zlib.compress(rows, 9))+chunk(b'IEND', b'')
    (folder/'albedo.png').write_bytes(png)
    manifest = dict(schema=1, id='cries-uv-demo-v1', name='Cries UV diagnostic', target='stock-rifle-material-v1',
                    image='albedo.png', width=256, height=256, format='rgba8', imageOrigin='top-left',
                    sha256=hashlib.sha256(png).hexdigest(), colorSpace='raw')
    (folder/'manifest.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
    return manifest


if __name__ == '__main__':
    print(json.dumps(generate(Path(sys.argv[1]))))
