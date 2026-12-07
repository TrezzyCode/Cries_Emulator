"""Bounded offline MDL49/VVD4/VTX7 bind-pose inspection, not a runtime importer.

Reads embedded VPK resources only. LOD0, no VVD fixups, triangle-list strips,
default skin family, and one explicitly named material. No animation/rig port.
Binary layout references: Valve source-sdk-2013 studio.h / optimize.h and
SourceIO's MDL49 format readers. No external parser code is executed.
"""
import argparse
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import re
import struct

from PIL import Image, ImageDraw

spec = importlib.util.spec_from_file_location('source_inspection', Path(__file__).with_name('Inspect-CriesSkinSource.py'))
source = importlib.util.module_from_spec(spec)
spec.loader.exec_module(source)


class Data:
    def __init__(self, data):
        if not 0 < len(data) <= 64 * 1024 * 1024:
            raise ValueError('Source file capacity')
        self.data = data

    def block(self, at, size):
        if not isinstance(at, int) or at < 0 or size < 0 or at + size > len(self.data):
            raise ValueError('Source range outside file')
        return self.data[at:at+size]

    def get(self, at, fmt='I'):
        return struct.unpack('<'+fmt, self.block(at, struct.calcsize('<'+fmt)))

    def u(self, at):
        return self.get(at)[0]

    def table(self, at, count, stride, limit):
        if not 0 <= count <= limit or count and at < 1:
            raise ValueError('Source table capacity/offset')
        self.block(at, count * stride)
        return range(at, at + count * stride, stride)

    def text(self, at):
        if at < 0 or at >= len(self.data):
            raise ValueError('String offset')
        end = self.data.find(b'\0', at, min(at+1024, len(self.data)))
        if end < 0:
            raise ValueError('Unterminated source string')
        return self.data[at:end].decode('utf-8', 'strict')


def mesh(mdl_bytes, vvd_bytes, vtx_bytes, material):
    mdl, vvd, vtx = map(Data, (mdl_bytes, vvd_bytes, vtx_bytes))
    if mdl.block(0, 4) != b'IDST' or mdl.u(4) != 49 or mdl.u(76) != len(mdl_bytes):
        raise ValueError('Only complete MDL49 files supported')
    checksum = mdl.u(8)
    if (vvd.block(0, 4) != b'IDSV' or vvd.u(4) != 4 or vvd.u(8) != checksum
            or vtx.u(0) != 7 or vtx.u(16) != checksum):
        raise ValueError('MDL/VVD/VTX versions or checksum mismatch')
    if vvd.u(12) != 1 or vtx.u(20) != 1 or vvd.u(48) != 0:
        raise ValueError('Only single LOD with no VVD fixups supported')
    vertex_total, vertex_data = vvd.u(16), vvd.u(56)
    if vertex_data < 64:
        raise ValueError('VVD vertex data overlaps header')
    vvd.table(vertex_data, vertex_total, 48, 1000000)
    replacement = vtx.u(24)
    if vtx.u(replacement) != 0:
        raise ValueError('VTX material replacement is unsupported')
    materials = [mdl.text(at+mdl.u(at)) for at in mdl.table(mdl.u(208), mdl.u(204), 64, 256)]
    if material not in materials:
        raise ValueError('Requested material absent from model')
    directories = [mdl.text(mdl.u(at)).replace('\\', '/').strip('/')
                   for at in mdl.table(mdl.u(216), mdl.u(212), 4, 64)]
    skin_refs, skin_families, skin_at = mdl.u(220), mdl.u(224), mdl.u(228)
    if not 1 <= skin_refs <= 256 or not 1 <= skin_families <= 256:
        raise ValueError('Skin table capacity')
    mdl.table(skin_at, skin_refs*skin_families, 2, 65536)
    skin = mdl.get(skin_at, 'H'*skin_refs)
    if any(n >= len(materials) for n in skin):
        raise ValueError('Default skin material index')
    body_count = mdl.u(232)
    if vtx.u(28) != body_count:
        raise ValueError('MDL/VTX body part mismatch')
    mdl_bodies = mdl.table(mdl.u(236), body_count, 16, 128)
    vtx_bodies = vtx.table(vtx.u(32), body_count, 8, 128)
    output = []
    visited_meshes = selected_vertices = selected_indices = 0
    for body_id, (mb, tb) in enumerate(zip(mdl_bodies, vtx_bodies)):
        model_count = mdl.u(mb+4)
        if vtx.u(tb) != model_count:
            raise ValueError('MDL/VTX model count mismatch')
        models = mdl.table(mb+mdl.u(mb+12), model_count, 148, 64)
        optimized = vtx.table(tb+vtx.u(tb+4), model_count, 8, 64)
        for model_id, (mo, to) in enumerate(zip(models, optimized)):
            if vtx.u(to) != 1:
                raise ValueError('Model LOD count mismatch')
            lo = to+vtx.u(to+4)
            vtx.block(lo, 12)
            model_vertices, byte_offset = mdl.u(mo+80), mdl.u(mo+84)
            if byte_offset % 48 or byte_offset//48 + model_vertices > vertex_total:
                raise ValueError('Model VVD vertex range')
            mesh_count = mdl.u(mo+72)
            visited_meshes += mesh_count
            if visited_meshes > 8192:
                raise ValueError('Model traversal budget')
            if vtx.u(lo) != mesh_count:
                raise ValueError('MDL/VTX mesh count mismatch')
            meshes = mdl.table(mo+mdl.u(mo+76), mesh_count, 116, 256)
            optimized_meshes = vtx.table(lo+vtx.u(lo+4), mesh_count, 9, 256)
            for mesh_id, (me, te) in enumerate(zip(meshes, optimized_meshes)):
                slot = mdl.u(me)
                if slot >= len(skin):
                    raise ValueError('Mesh skin reference')
                if materials[skin[slot]] != material:
                    continue
                count, first = mdl.u(me+8), mdl.u(me+12)
                if count < 1 or count > 65536 or first+count > model_vertices:
                    raise ValueError('Mesh vertex range')
                selected_vertices += count
                if selected_vertices > 131072:
                    raise ValueError('Selected vertex budget')
                vertices = []
                for index in range(count):
                    at = vertex_data+byte_offset+(first+index)*48
                    weights = vvd.get(at, '3f')
                    bone_ids = vvd.get(at+12, '3B')
                    bone_count = vvd.get(at+15, 'B')[0]
                    xyz_normal_uv = vvd.get(at+16, '8f')
                    if (not 1 <= bone_count <= 3 or any(not math.isfinite(x) for x in weights+xyz_normal_uv)
                            or any(not 0 <= x <= 1 for x in weights)
                            or abs(sum(weights[:bone_count])-1) > 0.01
                            or any(abs(x) > 1000000 for x in xyz_normal_uv[:3])
                            or any(abs(x) > 16 for x in xyz_normal_uv[3:])
                            or any(n >= mdl.u(156) for n in bone_ids[:bone_count])):
                        raise ValueError('Invalid VVD vertex/weight values')
                    vertices.append(dict(position=xyz_normal_uv[:3], normal=xyz_normal_uv[3:6],
                                         uv=xyz_normal_uv[6:8], weights=weights,
                                         boneIds=bone_ids, boneCount=bone_count))
                indices = []
                for sg in vtx.table(te+vtx.u(te+4), vtx.u(te), 25, 64):
                    n, rel, ni, ir, ns, sr = vtx.get(sg, '6I')
                    records = list(vtx.table(sg+rel, n, 9, 65536))
                    remap = [vtx.get(at+4, 'H')[0] for at in records]
                    if any(x >= count for x in remap):
                        raise ValueError('VTX original mesh vertex index')
                    vtx.table(sg+ir, ni, 2, 196608)
                    raw = vtx.get(sg+ir, 'H'*ni)
                    if any(i >= n for i in raw):
                        raise ValueError('VTX strip-group index')
                    consumed = 0
                    for strip in vtx.table(sg+sr, ns, 27, 128):
                        nc, offset, nv, vo, nb, flags, changes, changes_at = vtx.get(strip, '4IHBII')
                        if (flags != 1 or not nc or nc % 3 or offset != consumed or offset+nc > ni
                                or vo+nv > n or nb > 255):
                            raise ValueError('Only bounded contiguous triangle-list strips supported')
                        vtx.table(strip+changes_at, changes, 8, 256)
                        indices.extend(remap[i] for i in raw[offset:offset+nc])
                        consumed += nc
                    if consumed != ni or len(indices) > 196608:
                        raise ValueError('VTX strip coverage/capacity')
                if not indices or len(output) >= 16:
                    raise ValueError('Empty mesh or selected-mesh capacity')
                selected_indices += len(indices)
                if selected_indices > 393216:
                    raise ValueError('Selected index budget')
                output.append(dict(body=body_id, model=model_id, mesh=mesh_id, material=material,
                                   vertices=vertices, indices=indices))
    if not output:
        raise ValueError('No selected material geometry')
    return output, dict(checksum=checksum, bodyParts=body_count, boneCount=mdl.u(156),
                        vvdVertices=vertex_total, materialSearchDirectories=directories,
                        selectedMaterial=material, lod=0, skinFamily=0,
                        scope='Static bind-pose selected meshes, source bone weights retained; no rig/animation transfer')


def base_texture(vmt_bytes):
    text = vmt_bytes.decode('utf-8-sig', 'strict')
    text = re.sub(r'//[^\r\n]*', '', text)
    matches = re.findall(r'"\$basetexture"\s*"([^"\r\n]+)"', text, re.I)
    if len(matches) != 1:
        raise ValueError('Expected one explicit base texture; no VMT proxies or shaders executed')
    path = matches[0].replace('\\', '/')
    if ':' in path or any(p in ('', '.', '..') for p in path.split('/')):
        raise ValueError('Unsafe base texture path')
    return 'materials/'+path+'.vtf'


def run(args):
    base, skin = source.read_bounded(args.base_vpk), source.read_bounded(args.skin_vpk)
    if not args.model_entry.endswith('.mdl'):
        raise ValueError('Explicit MDL entry required')
    stem = args.model_entry[:-4]
    entries = [args.model_entry, stem+'.vvd', stem+'.dx90.vtx']
    files = [source.vpk_entry(base, p) for p in entries]
    parts, metadata = mesh(*files, args.material)
    candidates = ['materials/'+d+'/'+args.material+'.vmt' for d in metadata['materialSearchDirectories']]
    if args.vmt_entry.casefold() not in {p.casefold() for p in candidates}:
        raise ValueError('VMT path not resolved by model material/search directories')
    vmt = source.vpk_entry(skin, args.vmt_entry)
    texture_entry = base_texture(vmt)
    rgba, texture_info = source.decode_vtf(source.vpk_entry(skin, texture_entry))
    out = Path(args.output)
    if out.exists() or out.is_symlink():
        raise ValueError('Use a new private output directory')
    out.mkdir(parents=True)
    # Source alpha can carry material data; keep it separate from base RGB.
    rgba.convert('RGB').save(out/'base-color.png')
    rgba.getchannel('A').save(out/'material-alpha.png')
    image = rgba.convert('RGB').resize((1024, 1024))
    draw = ImageDraw.Draw(image)
    for part_id, part in enumerate(parts, 1):
        vertices, indices = part['vertices'], part['indices']
        with (out/f'part-{part_id:02d}.obj').open('w', encoding='ascii') as f:
            f.write('# Source bind pose, raw Source UV; no SO2 correspondence/animation claim\n')
            for v in vertices:
                f.write('v '+' '.join(f'{x:.9g}' for x in v['position'])+'\n')
            for v in vertices:
                f.write('vt '+' '.join(f'{x:.9g}' for x in v['uv'])+'\n')
            for i in range(0, len(indices), 3):
                f.write('f '+' '.join(f'{n+1}/{n+1}' for n in indices[i:i+3])+'\n')
                points = [tuple(round(max(-2, min(3, vertices[n]['uv'][k]))*1023) for k in (0, 1)) for n in indices[i:i+3]]
                draw.line(points+points[:1], fill='#fa7e98', width=1)
    image.save(out/'source-uv-on-base-color.png')
    (out/'selected-meshes.json').write_text(json.dumps(parts, separators=(',', ':')), encoding='utf-8')
    report = dict(schema=1, **metadata, selectedMeshes=len(parts),
                  vertices=sum(len(p['vertices']) for p in parts), triangles=sum(len(p['indices'])//3 for p in parts),
                  meshes=[dict(body=p['body'], model=p['model'], mesh=p['mesh'], vertices=len(p['vertices']),
                               triangles=len(p['indices'])//3) for p in parts],
                  sourceFiles=[dict(entry=p, sha256=hashlib.sha256(b).hexdigest()) for p, b in zip(entries, files)],
                  materialVmt=args.vmt_entry, textureEntry=texture_entry, texture=texture_info,
                  sourceMaterialResolution='Explicit MDL material and search directory -> skin VMT -> base texture',
                  redistribution='Private inspection only; source pack permission not established',
                  runtimeChanged=False, deployable=False)
    (out/'inspection.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(report))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('base-vpk', 'skin-vpk', 'model-entry', 'material', 'vmt-entry', 'output'):
        parser.add_argument('--'+name, required=True)
    try:
        run(parser.parse_args())
    except (ValueError, OSError, struct.error, UnicodeError) as e:
        parser.exit(1, f'Refused: {e}\n')
