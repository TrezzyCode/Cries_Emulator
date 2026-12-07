"""Offline source/UV evidence only. Never imports a pack or touches the emulator.

Requires Python 3 and Pillow. Narrow inputs: embedded VPK v2, single-frame/mip
VTF 7.3/7.4 BC2/BC3, and static, uncompressed GLB v2. Unknown variants refuse.
Outputs stay in a newly created private directory; do not publish game assets.
"""
import argparse
import binascii
import hashlib
import io
import json
import math
from pathlib import Path
import struct

from PIL import Image, ImageDraw

LIMIT = 64 * 1024 * 1024


def read_bounded(path):
    with Path(path).open('rb') as f:
        b = f.read(LIMIT + 1)
    if not b or len(b) > LIMIT:
        raise ValueError('Input exceeds 64 MiB or is empty')
    return b


def sha(b):
    return hashlib.sha256(b).hexdigest()


def vpk_entry(b, wanted):
    if len(b) < 28 or struct.unpack_from('<II', b) != (0x55AA1234, 2):
        raise ValueError('Expected VPK v2')
    tree, data_size = struct.unpack_from('<II', b, 8)
    end = 28 + tree
    if not tree or end > len(b) or data_size > len(b) - end:
        raise ValueError('Invalid VPK section bounds')
    at, seen, selected = 28, set(), None

    def string():
        nonlocal at
        stop = b.find(b'\0', at, min(end, at + 4097))
        if stop < 0:
            raise ValueError('Unterminated VPK string')
        s = b[at:stop].decode('utf-8', 'strict')
        at = stop + 1
        return s

    while (ext := string()):
        while (directory := string()):
            while (name := string()):
                if at + 18 > end:
                    raise ValueError('Truncated VPK entry')
                crc, pre, archive, offset, size, terminator = struct.unpack_from('<IHHIIH', b, at)
                at += 18
                path = f'{name}.{ext}' if directory == ' ' else f'{directory}/{name}.{ext}'
                if (terminator != 65535 or at + pre > end or '\\' in path or ':' in path
                        or path.startswith('/') or any(p in ('', '.', '..') for p in path.split('/'))
                        or path in seen or len(seen) >= 20000):
                    raise ValueError('Invalid/duplicate VPK path or entry')
                seen.add(path)
                if path == wanted:
                    if archive != 0x7fff or offset + size > data_size or pre + size > LIMIT:
                        raise ValueError('Selected VPK resource is external or out of bounds')
                    selected = b[at:at + pre] + b[end + offset:end + offset + size]
                    if binascii.crc32(selected) & 0xffffffff != crc:
                        raise ValueError('VPK entry CRC mismatch')
                at += pre
    if at != end or selected is None:
        raise ValueError('VPK tree extent mismatch or resource not found')
    return selected


def decode_vtf(b):
    if len(b) < 80 or b[:4] != b'VTF\0':
        raise ValueError('Invalid VTF signature')
    major, minor, header = struct.unpack_from('<III', b, 4)
    w, h, flags, frames = struct.unpack_from('<HHIH', b, 16)
    fmt, = struct.unpack_from('<I', b, 52)
    mips, depth, count = b[56], struct.unpack_from('<H', b, 63)[0], struct.unpack_from('<I', b, 68)[0]
    if ((major, minor) not in ((7, 3), (7, 4)) or not 1 <= w <= 4096
            or not 1 <= h <= 4096 or frames != 1 or depth != 1 or mips != 1
            or fmt not in (14, 15) or flags & 0x4000 or not 1 <= count <= 32
            or header < 80 + count * 8 or header > len(b)):
        raise ValueError('Unsupported VTF version, extent, format, frame/mip or resource table')
    images = []
    tags = set()
    for i in range(count):
        tag, offset = struct.unpack_from('<II', b, 80 + 8 * i)
        if tag & 0xffffff in tags:
            raise ValueError('Duplicate VTF resource')
        tags.add(tag & 0xffffff)
        if tag & 0xffffff == 0x30:
            if tag >> 24:
                raise ValueError('Unexpected high-resolution VTF resource flags')
            images.append(offset)
    length = ((w + 3) // 4) * ((h + 3) // 4) * 16
    if len(images) != 1 or images[0] < header or images[0] + length > len(b):
        raise ValueError('Invalid VTF image extent')
    # A minimal DDS envelope lets Pillow's BC2/BC3 decoder handle the pixel data.
    # Source alpha is retained separately: it can be material data, not opacity.
    dds = bytearray(128)
    dds[:4] = b'DDS '
    struct.pack_into('<7I', dds, 4, 124, 0x81007, h, w, length, 0, 1)
    struct.pack_into('<II4s', dds, 76, 32, 4, b'DXT3' if fmt == 14 else b'DXT5')
    struct.pack_into('<I', dds, 108, 0x1000)
    with Image.open(io.BytesIO(bytes(dds) + b[images[0]:images[0] + length])) as image:
        rgba = image.convert('RGBA')
        rgba.load()
    return rgba, dict(version=f'{major}.{minor}', width=w, height=h,
                      format='BC2/DXT3' if fmt == 14 else 'BC3/DXT5', mips=mips,
                      flags=flags, imageOffset=images[0], alphaRange=list(rgba.getchannel('A').getextrema()))


def glb_uv(b):
    if len(b) < 20 or struct.unpack_from('<4sII', b) != (b'glTF', 2, len(b)):
        raise ValueError('Invalid GLB header')
    at, chunks = 12, []
    while at < len(b):
        if at + 8 > len(b):
            raise ValueError('Truncated GLB chunk')
        size, kind = struct.unpack_from('<II', b, at)
        if size % 4 or at + 8 + size > len(b):
            raise ValueError('Invalid GLB chunk bounds')
        chunks.append((kind, b[at + 8:at + 8 + size]))
        at += 8 + size
    if len(chunks) != 2 or [x[0] for x in chunks] != [0x4e4f534a, 0x004e4942] or len(chunks[0][1]) > 1 << 20:
        raise ValueError('Expected bounded JSON + BIN GLB')
    j = json.loads(chunks[0][1])
    data = chunks[1][1]
    if (j.get('asset', {}).get('version') != '2.0'
            or j.get('skins') or j.get('animations') or j.get('images') or j.get('extensionsUsed')
            or len(j.get('buffers', [])) != 1 or j['buffers'][0].get('uri')
            or j['buffers'][0]['byteLength'] > len(data) or len(j.get('meshes', [])) != 1):
        raise ValueError('Expected one static uncompressed embedded mesh without textures')
    binary_end = j['buffers'][0]['byteLength']
    if type(binary_end) is not int or binary_end < 0:
        raise ValueError('Invalid GLB buffer length')

    def item(sequence, index):
        if type(index) is not int or not 0 <= index < len(sequence):
            raise ValueError('Invalid GLB object index')
        return sequence[index]

    def accessor(index, type_name, allowed):
        a = item(j['accessors'], index)
        if a.get('sparse') or a.get('normalized') or a['type'] != type_name or a['componentType'] not in allowed:
            raise ValueError('Unsupported accessor representation')
        v = item(j['bufferViews'], a['bufferView'])
        if v.get('buffer', 0) != 0:
            raise ValueError('Foreign GLB buffer')
        fmt, components = allowed[a['componentType']]
        width = struct.calcsize(fmt) * components
        stride, n = v.get('byteStride', width), a['count']
        start, view_size = v.get('byteOffset', 0), v['byteLength']
        relative = a.get('byteOffset', 0)
        if (any(type(x) is not int for x in (n, stride, relative, start, view_size))
                or not 0 < n <= 1000000 or stride < width or stride > 252 or relative < 0
                or start < 0 or start + view_size > binary_end
                or relative + stride * (n - 1) + width > view_size):
            raise ValueError('Accessor exceeds buffer view')
        return [struct.unpack_from('<' + fmt * components, data, start + relative + i * stride) for i in range(n)]

    primitive = j['meshes'][0]['primitives']
    if len(primitive) != 1 or primitive[0].get('mode', 4) != 4:
        raise ValueError('Expected one triangle primitive')
    p = primitive[0]
    uv = accessor(p['attributes']['TEXCOORD_0'], 'VEC2', {5126: ('f', 2)})
    points = accessor(p['attributes']['POSITION'], 'VEC3', {5126: ('f', 3)})
    indices = [x[0] for x in accessor(p['indices'], 'SCALAR', {5121: ('B', 1), 5123: ('H', 1), 5125: ('I', 1)})]
    if (len(uv) != len(points) or len(indices) % 3 or max(indices) >= len(uv)
            or any(not math.isfinite(x) for group in uv + points for x in group)):
        raise ValueError('Invalid vertex/index values')
    extent = [min(x[0] for x in uv), min(x[1] for x in uv), max(x[0] for x in uv), max(x[1] for x in uv)]
    if extent[0] < -0.01 or extent[1] < -0.01 or extent[2] > 1.01 or extent[3] > 1.01:
        raise ValueError('Tiled UVs require an explicit visualization policy')
    image = Image.new('RGB', (1024, 1024), '#161b20')
    draw = ImageDraw.Draw(image)
    for i in range(0, len(indices), 3):
        polygon = [(round(uv[n][0] * 1023), round(uv[n][1] * 1023)) for n in indices[i:i+3]]
        draw.line(polygon + polygon[:1], fill='#88bcda', width=1)
    return image, dict(vertices=len(uv), triangles=len(indices)//3, uvExtent=extent,
                       skeletons=0, animations=0, uvConvention='glTF image top-left; no SO2 mapping inferred')


def run(opt):
    source, model = read_bounded(opt.vpk), read_bounded(opt.glb)
    vtf = vpk_entry(source, opt.entry)
    rgba, texture_info = decode_vtf(vtf)
    uv_image, model_info = glb_uv(model)
    preview = read_bounded(opt.reference_preview)
    if len(preview) != 120 * 120 * 4:
        raise ValueError('Expected raw 120x120 RGBA reference preview')
    reference = Image.frombytes('RGBA', (120, 120), preview)
    if opt.reference_origin == 'bottom-left':
        reference = reference.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    report = dict(schema=1, purpose='Offline source inspection; not a loadable skin pack',
                  source=dict(vpkSha256=sha(source), entry=opt.entry, vtfSha256=sha(vtf), texture=texture_info),
                  model=dict(glbSha256=sha(model), **model_info),
                  reference=dict(previewSha256=sha(preview), width=120, height=120, origin=opt.reference_origin,
                                 targetMeshAvailable=False),
                  compatibility=dict(sourceVtfMatchesGlb='unverified; Source1 and CS2 assets are distinct',
                                     targetUvMapping='not available; no accurate SO2 bake possible yet',
                                     deployable=False, runtimeChanged=False))
    out = Path(opt.output)
    if out.exists() or out.is_symlink():
        raise ValueError('Output must be a new private directory')
    out.mkdir(parents=True)
    rgba.save(out / 'source-vtf-rgba.png')
    rgba.convert('RGB').save(out / 'source-vtf-rgb.png')
    rgba.getchannel('A').save(out / 'source-vtf-alpha.png')
    uv_image.save(out / 'source-glb-uv.png')
    reference.save(out / 'so2-atlas-preview.png')
    board = Image.new('RGB', (1320, 500), '#0d1014')
    draw = ImageDraw.Draw(board)
    panels = [(rgba.convert('RGB'), 'SOURCE1 BASE COLOR / NOT SO2-READY'),
              (uv_image, 'CS2 STATIC MODEL UV / DIFFERENT SOURCE'),
              (reference.convert('RGB'), 'SO2 120px ATLAS / NO TARGET MESH')]
    for i, (im, label) in enumerate(panels):
        board.paste(im.resize((416, 416), Image.Resampling.NEAREST), (12 + i * 440, 42))
        draw.text((12 + i * 440, 14), label, fill='#dae3ec')
    draw.text((12, 475), 'Offline evidence only. Panels are separate assets; no UV compatibility or in-game result is claimed.', fill='#aeb9c5')
    board.save(out / 'comparison.png')
    (out / 'inspection.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(dict(output=str(out), texture=texture_info, model=model_info, deployable=False)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vpk', required=True)
    parser.add_argument('--entry', required=True)
    parser.add_argument('--glb', required=True)
    parser.add_argument('--reference-preview', required=True)
    parser.add_argument('--reference-origin', required=True, choices=('top-left', 'bottom-left'))
    parser.add_argument('--output', required=True)
    try:
        run(parser.parse_args())
    except (ValueError, KeyError, IndexError, OSError, struct.error) as error:
        parser.exit(1, f'Refused: {error}\n')
