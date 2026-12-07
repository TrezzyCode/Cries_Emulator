"""Export one validated private mesh diagnostic to OBJ and UV diagrams.

Requires Pillow. Never reads the game or arms capture. Input is the private
header.bin/geometry.bin pair written by the paired capture controller.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
from PIL import Image, ImageDraw


def decode(header, data):
    if len(header) != 512 or len(data) > 2097152:
        raise ValueError('Mesh file size')
    def u(at):
        return struct.unpack_from('<I', header, at)[0]
    if (tuple(u(x) for x in (0, 12, 36, 60)) != (0x434d4553, 2097152, 0, 4) or u(4) not in (1, 2)
            or u(32) == 0 or u(32) % 2 or u(56) != len(data)
            or hashlib.sha256(data).digest() != header[64:96]):
        raise ValueError('Mesh header or digest')
    n, count, vb, ib = (u(x) for x in (200, 204, 216, 220))
    if not (1 <= n <= 65536 and 3 <= count <= 196608 and count % 3 == 0
            and vb == n * 20 and ib == count * 4 and vb + ib == len(data)):
        raise ValueError('Mesh geometry bounds')
    if u(4) == 2:
        world = struct.unpack_from('<16f', header, 416)
        if (u(400) != 8 or not 1 <= u(408) <= 8 or u(412) or any(header[504:])
                or any(not math.isfinite(x) or abs(x) > 1000000 for x in world)):
            raise ValueError('Mesh part matrix/ordinal')
    vertices = list(struct.iter_unpack('<5f', data[:vb]))
    indices = [x[0] for x in struct.iter_unpack('<I', data[vb:])]
    st = struct.unpack_from('<4f', header, 352)
    if any(not math.isfinite(x) or abs(x) > 1000000 for x in st):
        raise ValueError('Texture transform')
    if any(not math.isfinite(x) or abs(x) > (1000000 if i < 3 else 16)
           for vertex in vertices for i, x in enumerate(vertex)) or max(indices) >= n:
        raise ValueError('Mesh coordinate/index values')
    return vertices, indices, st


def export(folder, output):
    folder, out = Path(folder), Path(output)
    with (folder / 'header.bin').open('rb') as f:
        header = f.read(513)
    with (folder / 'geometry.bin').open('rb') as f:
        data = f.read(2097153)
    vertices, indices, st = decode(header, data)
    if out.exists() or out.is_symlink():
        raise ValueError('Use a new private output directory')
    out.mkdir(parents=True)
    with (out / 'submitted-primitive.obj').open('w', encoding='ascii') as f:
        f.write('# One submitted primitive; raw draw-space positions, not a whole/undeformed weapon\n')
        for x, y, z, _, _ in vertices:
            f.write(f'v {x:.9g} {y:.9g} {z:.9g}\n')
        for _, _, _, u, v in vertices:
            f.write(f'vt {u:.9g} {v:.9g}\n')
        for i in range(0, len(indices), 3):
            f.write('f ' + ' '.join(f'{n+1}/{n+1}' for n in indices[i:i+3]) + '\n')
    if struct.unpack_from('<I', header, 4)[0] == 2:
        world = struct.unpack_from('<16f', header, 416)
        # Exact captured vec4 columns, no guessed rig or viewmodel conversion.
        with (out / 'submitted-world.obj').open('w', encoding='ascii') as f:
            f.write('# Captured draw transform, cross-frame assembly NOT verified\n')
            for x, y, z, _, _ in vertices:
                xyz = [world[k]*x+world[4+k]*y+world[8+k]*z+world[12+k] for k in range(3)]
                f.write('v '+' '.join(f'{v:.9g}' for v in xyz)+'\n')
            for _, _, _, u, v in vertices:
                f.write(f'vt {u:.9g} {v:.9g}\n')
            for i in range(0, len(indices), 3):
                f.write('f '+' '.join(f'{n+1}/{n+1}' for n in indices[i:i+3])+'\n')
    extents = {}
    for transformed in (False, True):
        name = 'uv-material' if transformed else 'uv-raw'
        uv = [(p[3]*st[0]+st[2], p[4]*st[1]+st[3]) if transformed else (p[3], p[4]) for p in vertices]
        extents[name] = [min(p[0] for p in uv), min(p[1] for p in uv), max(p[0] for p in uv), max(p[1] for p in uv)]
        image = Image.new('RGB', (1024, 1024), '#151b20')
        draw = ImageDraw.Draw(image)
        # Draw the central 0..1 tile without guessing the game's sampler wrap.
        # Bound coordinates before drawing; extrema remain explicit in JSON.
        for i in range(0, len(indices), 3):
            points = [(round(max(-2, min(3, uv[n][0]))*1023), round((1-max(-2, min(3, uv[n][1])))*1023)) for n in indices[i:i+3]]
            draw.line(points+points[:1], fill='#8ec1da', width=1)
        image.save(out / (name+'.png'))
    report = dict(schema=1, vertices=len(vertices), triangles=len(indices)//3,
                  payloadSha256=hashlib.sha256(data).hexdigest(), textureSha256=header[320:352].hex(),
                  textureTransform=list(st), uvExtents=extents,
                  scope='One submitted primitive; source pose/whole-weapon completeness and skin UV correspondence unverified',
                  diagram='Central 0..1 tile; OpenGL V flipped for PNG; wrapping not inferred', runtimeChanged=False)
    (out / 'summary.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    if struct.unpack_from('<I', header, 4)[0] == 2:
        report.update(part=struct.unpack_from('<I', header, 408)[0],
                      objectToWorldColumns=list(struct.unpack_from('<16f', header, 416)),
                      sceneSequence=struct.unpack_from('<Q', header, 480)[0],
                      resetSequence=struct.unpack_from('<Q', header, 488)[0],
                      drawSequence=struct.unpack_from('<Q', header, 496)[0])
        (out / 'summary.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(report))
    return report


def export_batch(folder, output):
    folder, out = Path(folder), Path(output)
    parts = sorted(p for p in folder.iterdir() if p.name.startswith('part-') and p.is_dir())
    if not 1 <= len(parts) <= 8 or [p.name for p in parts] != [f'part-{i:02d}' for i in range(1, len(parts)+1)]:
        raise ValueError('Bounded contiguous part directories required')
    if out.exists() or out.is_symlink():
        raise ValueError('Use a new private output directory')
    out.mkdir(parents=True)
    reports = [export(p, out / p.name) for p in parts if (p / 'geometry.bin').is_file()]
    report = dict(schema=2, parts=reports, capturedParts=len(parts), exportedParts=len(reports),
                  vertices=sum(p['vertices'] for p in reports), triangles=sum(p['triangles'] for p in reports),
                  sameSceneReset=len({(p['sceneSequence'], p['resetSequence']) for p in reports}) == 1 if reports else False,
                  scope='Independent submitted parts. Same scene/reset is necessary but not sufficient for a common pose. No automatic complete-weapon or rig claim.',
                  runtimeChanged=False)
    (out / 'parts-summary.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(report))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', required=True)
    parser.add_argument('--output', required=True)
    args = parser.parse_args()
    try:
        (export_batch if (Path(args.capture) / 'parts.json').is_file() else export)(args.capture, args.output)
    except (ValueError, OSError, struct.error) as e:
        parser.exit(1, f'Refused: {e}\n')
