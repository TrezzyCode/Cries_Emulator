"""Offline Source1 MDL49 skeleton and limited embedded raw-clip decoding.

Authored bounded reader: ordinary per-bone RAW/RLE clips only, including the
separately stored terminal frame of sectioned animations. Not a sequence player,
CS2 importer, runtime hook or SO2 action detector. No external asset code runs.
Layout/semantics: Valve studio.h, studio.cpp and compressed_vector.h.
"""
import argparse
import hashlib
import importlib.util
import json
import math
from pathlib import Path

spec = importlib.util.spec_from_file_location('mesh_source', Path(__file__).with_name('Inspect-CriesSource1Mesh.py'))
mesh_source = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mesh_source)
Data = mesh_source.Data


def finite(values, bound=1000000):
    if any(not math.isfinite(x) or abs(x) > bound for x in values):
        raise ValueError('Nonfinite/out-of-range animation values')
    return values


def unit(q):
    finite(q, 2)
    length = math.sqrt(sum(x*x for x in q))
    if not .98 < length < 1.02:
        raise ValueError('Invalid quaternion magnitude')
    return tuple(x/length for x in q)


def euler_quat(a):
    finite(a)
    sx, sy, sz = (math.sin(x*.5) for x in a)
    cx, cy, cz = (math.cos(x*.5) for x in a)
    return unit((sx*cy*cz-cx*sy*sz, cx*sy*cz+sx*cy*sz,
                 cx*cy*sz-sx*sy*cz, cx*cy*cz+sx*sy*sz))


def packed_quat(d, at, width):
    bits = int.from_bytes(d.block(at, width), 'little')
    if width == 6:
        xyz = (((bits&65535)-32768)/32768, (((bits>>16)&65535)-32768)/32768,
               (((bits>>32)&32767)-16384)/16384)
    elif width == 8:
        xyz = tuple((((bits>>(21*k))&2097151)-1048576)/1048576.5 for k in range(3))
    else:
        raise ValueError('Packed quaternion width')
    remaining = 1-sum(x*x for x in xyz)
    if remaining < -.0002:
        raise ValueError('Packed quaternion outside sphere')
    w = math.sqrt(max(0, remaining)) * (-1 if bits>>(width*8-1) else 1)
    return unit((*xyz, w))


def rle(d, at, frames):
    if not 1 <= frames <= 4096:
        raise ValueError('RLE frame budget')
    result = []
    while len(result) < frames:
        valid, total = d.get(at, '2B')
        at += 2
        if not 1 <= valid <= total:
            raise ValueError('Invalid RLE packet')
        values = d.get(at, 'h'*valid)
        at += valid*2
        result.extend(values)
        result.extend([values[-1]]*(total-valid))
    return result[:frames]


def axes(d, at, frames, base, scale):
    offsets = d.get(at, '3h')
    if any(x < 0 or 0 < x < 6 for x in offsets):
        raise ValueError('Invalid animation channel pointer')
    channels = [rle(d, at+rel, frames) if rel else [0]*frames for rel in offsets]
    return [finite(tuple(base[k]+channels[k][f]*scale[k] for k in range(3))) for f in range(frames)]


def hierarchy(bones):
    order, state = [], [0]*len(bones)
    def visit(i):
        if state[i] == 1:
            raise ValueError('Cyclic bone hierarchy')
        if state[i] == 2:
            return
        state[i] = 1
        parent = bones[i]['parent']
        if parent != -1:
            if not 0 <= parent < len(bones):
                raise ValueError('Bone parent index')
            visit(parent)
        state[i] = 2
        order.append(i)
    for i in range(len(bones)):
        visit(i)
    return order


def pose_matrix(pose):
    if len(pose) != 7:
        raise ValueError('Pose arity')
    px, py, pz = finite(pose[:3])
    x, y, z, w = unit(pose[3:])
    return [[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w), px],
            [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w), py],
            [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y), pz],
            [0, 0, 0, 1]]


def multiply(left, right):
    return [[sum(left[i][k]*right[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def skin_palette(bones, pose):
    """Offline linear-blend skinning matrices. No renderer, IK or interpolation."""
    if not 0 < len(bones) <= 128 or len(pose) != len(bones):
        raise ValueError('Pose bone count')
    world, palette = [None]*len(bones), [None]*len(bones)
    for i in hierarchy(bones):
        local = pose_matrix(pose[i])
        parent = bones[i]['parent']
        world[i] = local if parent == -1 else multiply(world[parent], local)
        inverse = bones[i]['inverseBindRows']
        if len(inverse) != 12:
            raise ValueError('Inverse bind matrix arity')
        finite(inverse)
        palette[i] = multiply(world[i], [list(inverse[k:k+4]) for k in (0,4,8)]+[[0,0,0,1]])
        finite([x for row in palette[i] for x in row])
    return palette


def skeleton(d):
    bones = []
    for i, at in enumerate(d.table(d.u(160), d.u(156), 216, 128)):
        bones.append(dict(id=i, name=d.text(at+d.u(at)), parent=d.get(at+4, 'i')[0],
                          position=finite(d.get(at+32, '3f')), quaternion=unit(d.get(at+44, '4f')),
                          euler=finite(d.get(at+60, '3f')), positionScale=finite(d.get(at+72, '3f')),
                          rotationScale=finite(d.get(at+84, '3f')),
                          inverseBindRows=finite(d.get(at+96, '12f'))))
    if not bones or len({b['name'] for b in bones}) != len(bones):
        raise ValueError('Empty/duplicate bone names')
    return bones, hierarchy(bones)


def decode_section(d, start, frames, bones):
    poses = [[list(b['position'])+list(b['quaternion']) for b in bones] for _ in range(frames)]
    seen, at = set(), start
    for _ in range(len(bones)+1):
        bone, flags, next_at = d.get(at, 'BBh')
        if bone == 255:
            return poses
        if bone >= len(bones) or bone in seen or flags&~47 or next_at and next_at < 4:
            raise ValueError('Invalid/duplicate/unsupported animation bone')
        seen.add(bone)
        if (bool(flags&1)+bool(flags&4)>1 or sum(bool(flags&x) for x in (2,8,32))>1):
            raise ValueError('Conflicting animation encodings')
        b, cursor = bones[bone], at+4
        rotation = [b['quaternion']]*frames
        position = [b['position']]*frames
        if flags&2:
            rotation = [packed_quat(d, cursor, 6)]*frames
            cursor += 6
        elif flags&32:
            rotation = [packed_quat(d, cursor, 8)]*frames
            cursor += 8
        elif flags&8:
            rotation = [euler_quat(x) for x in axes(d, cursor, frames, b['euler'], b['rotationScale'])]
            cursor += 6
        if flags&1:
            position = [finite(d.get(cursor, '3e'))]*frames
        elif flags&4:
            position = axes(d, cursor, frames, b['position'], b['positionScale'])
        for f in range(frames):
            poses[f][bone] = list(position[f])+list(rotation[f])
        if not next_at:
            return poses
        at += next_at
    raise ValueError('Animation bone-chain budget')


def section_frame(frame, count, section_frames):
    if not 0 <= frame < count:
        raise ValueError('Clip frame index')
    if not section_frames:
        return 0, frame
    if count > section_frames and frame == count-1:
        return count//section_frames+1, 0
    return divmod(frame, section_frames)


def decode_clip(d, at, bones):
    name, fps, flags, count = d.text(at+d.u(at+4)), d.get(at+8, 'f')[0], d.u(at+12), d.u(at+16)
    if not math.isfinite(fps) or not 0 < fps <= 1000 or not 1 <= count <= 4096:
        raise ValueError('Clip time/frame budget')
    if flags&~1 or d.u(at+20) or d.u(at+60) or d.u(at+72):
        raise ValueError('Frameanim/delta/movement/IK/hierarchy clips unsupported')
    section_at, section_frames = d.u(at+80), d.u(at+84)
    if bool(section_at) != bool(section_frames):
        raise ValueError('Incomplete section header')
    if section_frames:
        if not 1 <= section_frames <= 4096:
            raise ValueError('Section frame budget')
        starts = []
        for entry in d.table(at+section_at, count//section_frames+2, 8, 4098):
            block, relative = d.get(entry, '2I')
            if block or relative < 100:
                raise ValueError('External/absent animation section unsupported')
            starts.append(at+relative)
    else:
        if d.u(at+52) or d.u(at+56) < 100:
            raise ValueError('External/absent animation block unsupported')
        starts = [at+d.u(at+56)]
    refs = [section_frame(f, count, section_frames) for f in range(count)]
    needed = {}
    for section, frame in refs:
        needed[section] = max(needed.get(section, 0), frame+1)
    cache = {section:decode_section(d, starts[section], frames, bones) for section, frames in needed.items()}
    return dict(name=name, fps=fps, frames=count, looping=bool(flags&1),
                durationSeconds=(count-1)/fps, sectionFrames=section_frames,
                poses=[cache[section][frame] for section, frame in refs],
                poseFormat='Per frame, per bone: local x y z qx qy qz qw')


def inspect(data, decode=False):
    d = Data(data)
    if d.block(0,4) != b'IDST' or d.u(4) != 49 or d.u(76) != len(data):
        raise ValueError('Expected complete Source1 MDL49')
    bones, order = skeleton(d)
    clips, total = [], 0
    for at in d.table(d.u(184), d.u(180), 100, 256):
        fps, count = d.get(at+8, 'f')[0], d.u(at+16)
        if not math.isfinite(fps) or not 0 < fps <= 1000 or not 1 <= count <= 4096:
            raise ValueError('Clip metadata budget')
        total += count*len(bones)
        if total > 250000:
            raise ValueError('Aggregate animation pose budget')
        row = dict(name=d.text(at+d.u(at+4)), fps=fps, frames=count, flags=d.u(at+12),
                   durationSeconds=(count-1)/fps, decoded=False)
        if decode:
            try:
                row.update(decode_clip(d, at, bones), decoded=True)
            except ValueError as error:
                row['reason'] = str(error)
        clips.append(row)
    sequences = []
    for at in d.table(d.u(192), d.u(188), 212, 256):
        gx, gy = d.get(at+68, '2I')
        if not 1 <= gx <= 64 or not 1 <= gy <= 64 or gx*gy > 4096:
            raise ValueError('Sequence blend grid budget')
        n = gx*gy
        d.table(at+d.u(at+60), n, 2, 4096)
        refs = d.get(at+d.u(at+60), 'h'*n)
        if any(not 0 <= x < len(clips) for x in refs):
            raise ValueError('Sequence animation reference')
        sequences.append(dict(name=d.text(at+d.u(at+4)), clipIndices=refs,
                              autoLayers=d.u(at+148), eventCount=d.u(at+24)))
    return dict(schema=1, sourceFormat='Source1 MDL49, not CS2 Source2',
                mdlSha256=hashlib.sha256(data).hexdigest(), boneCount=len(bones), bones=bones,
                hierarchyOrder=order, clips=clips, sequences=sequences,
                includeModelCount=d.u(336), externalAnimBlockCount=d.u(352),
                allRawClipsDecoded=bool(clips) and all(c['decoded'] for c in clips),
                scope='Raw local clip poses only; sequence blends/events/IK, SO2 action detection and runtime rendering not implemented',
                animationProvenance='Community pack; identity to original Valve animations unverified',
                runtimeChanged=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vpk', required=True)
    parser.add_argument('--model-entry', required=True)
    parser.add_argument('--output', required=True)
    parser.add_argument('--decode', action='store_true')
    args = parser.parse_args()
    try:
        raw = mesh_source.source.vpk_entry(mesh_source.source.read_bounded(args.vpk), args.model_entry)
        result = inspect(raw, args.decode)
        out = Path(args.output)
        if out.exists() or out.is_symlink():
            raise ValueError('Use a new private output directory')
        out.mkdir(parents=True)
        (out/'animation-source.json').write_text(json.dumps(result, separators=(',', ':')), encoding='utf-8')
        print(json.dumps(dict(bones=result['boneCount'], sequences=len(result['sequences']),
                              clips=[{k:v for k,v in c.items() if k != 'poses'} for c in result['clips']],
                              runtimeChanged=False)))
    except (ValueError, OSError, UnicodeError) as error:
        parser.exit(1, f'Refused: {error}\n')
