"""Offline, bounded glTF2 skin/animation compatibility and sampling checks.

No game/emulator access. Embedded GLB only, no geometry extensions/sparse accessors,
LINEAR/STEP TRS tracks, named-bone binding between explicitly supplied assets.
Clearcoat/iridescence declarations are recorded but not rendered.
This is diagnostic playback math, not runtime replacement admission.
glTF conventions: Khronos glTF 2.0 specification (column-major matrices, SLERP).
"""
import argparse
import bisect
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import struct

spec = importlib.util.spec_from_file_location('pose_math', Path(__file__).with_name('Inspect-CriesSource1Animation.py'))
pose_math = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pose_math)
finite, unit = pose_math.finite, pose_math.unit
IDENTITY = [[1,0,0,0], [0,1,0,0], [0,0,1,0], [0,0,0,1]]


class Gltf:
    def __init__(self, data):
        if not 20 <= len(data) <= 64*1024*1024 or struct.unpack_from('<4sII', data) != (b'glTF', 2, len(data)):
            raise ValueError('GLB size/header')
        chunks, at = [], 12
        while at < len(data):
            if at+8 > len(data):
                raise ValueError('GLB chunk header')
            size, kind = struct.unpack_from('<II', data, at)
            at += 8
            if size%4 or at+size > len(data):
                raise ValueError('GLB chunk bounds')
            chunks.append((kind, data[at:at+size]))
            at += size
        if [c[0] for c in chunks] != [0x4e4f534a, 0x004e4942]:
            raise ValueError('Expected JSON and embedded BIN only')
        self.doc, self.data = json.loads(chunks[0][1]), chunks[1][1]
        self.content_sha256 = hashlib.sha256(data).hexdigest()
        j = self.doc
        self.ignored_material_extensions = sorted(set(j.get('extensionsUsed',[])))
        if (j.get('asset',{}).get('version') != '2.0'
                or set(self.ignored_material_extensions)-{'KHR_materials_iridescence','KHR_materials_clearcoat'}
                or j.get('extensionsRequired')
                or len(j.get('buffers',[])) != 1 or j['buffers'][0].get('uri')):
            raise ValueError('Unsupported external/extended GLB')
        self.end = j['buffers'][0]['byteLength']
        if type(self.end) is not int or not 0 <= self.end <= len(self.data):
            raise ValueError('GLB buffer length')
        if len(j.get('nodes',[])) > 256 or len(j.get('animations',[])) > 512 or len(j.get('accessors',[])) > 100000:
            raise ValueError('GLB table budget')
        names = [n.get('name') for n in j.get('nodes',[]) if n.get('name')]
        if len(names) != len(set(names)):
            raise ValueError('Ambiguous duplicate node names')
        self.parents = [-1]*len(j.get('nodes',[]))
        for parent, node in enumerate(j.get('nodes',[])):
            for child in node.get('children',[]):
                if type(child) is not int or not 0 <= child < len(self.parents) or self.parents[child] != -1:
                    raise ValueError('Node child/multiple parent')
                self.parents[child] = parent
        self.order = pose_math.hierarchy([dict(parent=p) for p in self.parents])

    @classmethod
    def read(cls, path):
        with Path(path).open('rb') as f:
            data = f.read(64*1024*1024+1)
        return cls(data)

    @staticmethod
    def item(table, index):
        if type(index) is not int or not 0 <= index < len(table):
            raise ValueError('GLB table index')
        return table[index]

    def accessor(self, index, expected=None, maximum=1000000):
        j = self.doc
        a = self.item(j.get('accessors',[]), index)
        if 'sparse' in a or expected and a['type'] != expected:
            raise ValueError('Accessor representation')
        types = {5120:('b',1),5121:('B',1),5122:('h',2),5123:('H',2),5125:('I',4),5126:('f',4)}
        shapes = {'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
        if a['componentType'] not in types or a['type'] not in shapes:
            raise ValueError('Accessor component type')
        fmt, width = types[a['componentType']]
        components = shapes[a['type']]
        v = self.item(j.get('bufferViews',[]), a.get('bufferView'))
        start, relative, size = v.get('byteOffset',0), a.get('byteOffset',0), v['byteLength']
        stride, count = v.get('byteStride', width*components), a['count']
        if (v.get('buffer',0) != 0 or any(type(x) is not int for x in (start,relative,size,stride,count))
                or not 1 <= count <= maximum or stride < width*components or stride > 256
                or start < 0 or relative < 0 or size < 0 or start+size > self.end
                or relative+(count-1)*stride+width*components > size or (start+relative)%width):
            raise ValueError('Accessor buffer bounds')
        normalized = a.get('normalized',False)
        if normalized and a['componentType'] not in (5120,5121,5122,5123):
            raise ValueError('Invalid normalized accessor')
        values = [struct.unpack_from('<'+fmt*components, self.data, start+relative+i*stride) for i in range(count)]
        if normalized:
            maximum = {5120:127,5121:255,5122:32767,5123:65535}[a['componentType']]
            values = [tuple(max(-1,x/maximum) for x in row) for row in values]
        for row in values:
            finite(row)
        return values


def matrix(values):
    if len(values) != 16:
        raise ValueError('Matrix arity')
    finite(values)
    result = [[values[i+4*j] for j in range(4)] for i in range(4)]
    if any(abs(a-b)>1e-5 for a,b in zip(result[3],[0,0,0,1])):
        raise ValueError('Non-affine skeleton/node matrix')
    return result


def tracks(asset, name):
    clips = [a for a in asset.doc.get('animations',[]) if a.get('name') == name]
    if len(clips) != 1:
        raise ValueError('Missing/ambiguous animation name')
    clip, result, total, duration = clips[0], {}, 0, 0
    if len(clip.get('channels',[])) > 1024:
        raise ValueError('Animation channel budget')
    for channel in clip.get('channels',[]):
        target = channel['target']
        node = asset.item(asset.doc['nodes'], target['node'])
        path = target['path']
        if not node.get('name') or path not in ('translation','rotation','scale'):
            raise ValueError('Only named TRS animation targets supported')
        sampler = asset.item(clip['samplers'], channel['sampler'])
        for key in ('input','output'):
            accessor=asset.item(asset.doc['accessors'],sampler[key])
            if accessor['componentType'] != 5126 or accessor.get('normalized'):
                raise ValueError('Floating animation samples required')
        interpolation = sampler.get('interpolation','LINEAR')
        if interpolation not in ('LINEAR','STEP'):
            raise ValueError('Animation interpolation unsupported')
        times = [x[0] for x in asset.accessor(sampler['input'],'SCALAR',16384)]
        values = asset.accessor(sampler['output'], 'VEC4' if path == 'rotation' else 'VEC3',16384)
        if (len(times) != len(values) or times[0] < 0 or times[-1] > 600
                or any(a >= b for a,b in zip(times,times[1:]))):
            raise ValueError('Animation sample time/count')
        total += len(times)
        if total > 500000:
            raise ValueError('Selected animation sample budget')
        if path == 'rotation':
            values = [unit(q) for q in values]
        key = node['name'],path
        if key in result:
            raise ValueError('Duplicate animation property')
        result[key] = times,values,interpolation
        duration = max(duration,times[-1])
    if not result:
        raise ValueError('Empty animation')
    return result,duration


def sample(track, time, rotation=False):
    times, values, interpolation = track
    if not math.isfinite(time):
        raise ValueError('Nonfinite sample time')
    left = max(0,min(len(times)-1,bisect.bisect_right(times,time)-1))
    if left == len(times)-1 or time <= times[0] or interpolation == 'STEP':
        return values[left]
    amount = (time-times[left])/(times[left+1]-times[left])
    a,b = values[left],values[left+1]
    if not rotation:
        return tuple(x+(y-x)*amount for x,y in zip(a,b))
    dot = sum(x*y for x,y in zip(a,b))
    if dot < 0:
        b, dot = tuple(-x for x in b), -dot
    dot = max(-1,min(1,dot))
    if dot > .9995:
        return unit(tuple(x+(y-x)*amount for x,y in zip(a,b)))
    angle = math.acos(dot)
    return unit(tuple((math.sin((1-amount)*angle)*x+math.sin(amount*angle)*y)/math.sin(angle) for x,y in zip(a,b)))


def local_pose_at(model, animation, time, reset_normalization=False):
    result=[]
    for node in model.doc.get('nodes',[]):
        if reset_normalization and node.get('name') == 'normalization':
            result.append(dict(matrix=IDENTITY));continue
        else:
            p = animation.get((node.get('name'),'translation'))
            r = animation.get((node.get('name'),'rotation'))
            s = animation.get((node.get('name'),'scale'))
            if 'matrix' in node:
                if p or r or s:
                    raise ValueError('Animated matrix node requires explicit conversion')
                result.append(dict(matrix=matrix(node['matrix'])));continue
            else:
                position = sample(p,time) if p else node.get('translation',[0,0,0])
                rotation = sample(r,time,True) if r else node.get('rotation',[0,0,0,1])
                scale = sample(s,time) if s else node.get('scale',[1,1,1])
                if len(scale) != 3:
                    raise ValueError('Scale arity')
                finite(scale,100)
                result.append(dict(translation=tuple(position),rotation=tuple(rotation),scale=tuple(scale)))
    return result


def world_from_pose(model, pose):
    if len(pose)!=len(model.parents):
        raise ValueError('Local pose/model node count')
    world=[None]*len(model.parents)
    for i in model.order:
        state=pose[i]
        if set(state)=={'matrix'}:
            local=matrix([state['matrix'][r][c] for c in range(4) for r in range(4)])
        elif set(state)=={'translation','rotation','scale'}:
            position,rotation,scale=state['translation'],state['rotation'],state['scale']
            if len(position)!=3 or len(rotation)!=4 or len(scale)!=3:
                raise ValueError('Local pose TRS arity')
            finite(scale,100)
            local=pose_math.pose_matrix(list(position)+list(rotation))
            for row in range(3):
                for col in range(3):local[row][col]*=scale[col]
        else:
            raise ValueError('Explicit matrix or TRS pose required')
        parent = model.parents[i]
        world[i] = local if parent == -1 else pose_math.multiply(world[parent],local)
        finite([x for row in world[i] for x in row])
    return world


def globals_at(model, animation, time, reset_normalization=False):
    return world_from_pose(model,local_pose_at(model,animation,time,reset_normalization))


def geometry(model):
    result, count, index_count = [], 0, 0
    for node_id,node in enumerate(model.doc.get('nodes',[])):
        if 'mesh' not in node or 'skin' not in node:
            continue
        skin = model.item(model.doc.get('skins',[]),node['skin'])
        joint_ids = skin['joints']
        if not 1 <= len(joint_ids) <= 128:
            raise ValueError('Skin joint budget')
        for i in joint_ids:
            if not model.item(model.doc['nodes'],i).get('name'):
                raise ValueError('Named skin joints required for diagnostic binding')
        inverse = model.accessor(skin['inverseBindMatrices'],'MAT4')
        if len(inverse) != len(joint_ids):
            raise ValueError('Inverse bind count')
        for primitive_id,primitive in enumerate(model.item(model.doc['meshes'],node['mesh'])['primitives']):
            if primitive.get('mode',4) != 4 or primitive.get('targets'):
                raise ValueError('Only ordinary skinned triangles supported')
            attributes = primitive['attributes']
            position = model.accessor(attributes['POSITION'],'VEC3',262144)
            joints = model.accessor(attributes['JOINTS_0'],'VEC4',262144)
            weights = model.accessor(attributes['WEIGHTS_0'],'VEC4',262144)
            indices = [x[0] for x in model.accessor(primitive['indices'],'SCALAR',786432)]
            count += len(position)
            index_count += len(indices)
            if (len(joints) != len(position) or len(weights) != len(position) or count > 262144
                    or not indices or len(indices)%3 or index_count>786432
                    or any(type(x) is not int or not 0 <= x < len(position) for x in indices)):
                raise ValueError('Skin geometry count/index bounds')
            used = set()
            for js,ws in zip(joints,weights):
                if any(type(j) is not int or not 0 <= j < len(joint_ids) for j in js) or any(not 0 <= w <= 1 for w in ws) or abs(sum(ws)-1)>.002:
                    raise ValueError('Skin joint/weight values')
                used.update(joint_ids[j] for j,w in zip(js,ws) if w > 0)
            result.append(dict(node=node_id,primitive=primitive_id,positions=position,joints=joints,weights=weights,
                               indices=indices,jointNodes=joint_ids,inverseBind=[matrix(x) for x in inverse],
                               weightedBones=sorted(model.doc['nodes'][i].get('name','') for i in used)))
    if not result or len(result)>16:
        raise ValueError('Skinned primitive capacity')
    return result


def skin_matrices(part, world, attachment=None):
    """World-space palettes; caller supplies an explicitly chosen attachment."""
    if len(part['jointNodes']) != len(part['inverseBind']):
        raise ValueError('Palette arity')
    result=[]
    for node,inverse in zip(part['jointNodes'],part['inverseBind']):
        value=pose_math.multiply(Gltf.item(world,node),inverse)
        if attachment is not None:
            value=pose_math.multiply(attachment,value)
        finite([x for row in value for x in row])
        result.append(value)
    return result


def source2_viewmodel_basis_inverse(arms, weapon, animation):
    """Cancel ONE duplicated export basis at the weapon mount, not in skin binds.

    This explicitly recognizes the checked Source2Viewer candidate convention.
    It is not an arbitrary-rig retargeter. The fixed rotation is independently
    verified from root_motion and weapon tracks; source locals/IBMs stay intact.
    See the resource author's documented independent arm/weapon export setup:
    https://github.com/apich/cs2-web/blob/main/client/viewmodel.js
    """
    arm_names={n.get('name') for n in arms.doc['nodes']}
    weapon_names={n.get('name') for n in weapon.doc['nodes']}
    if not {'root_motion','wpn','hand_R'} <= arm_names or not {'weapon','weapon_offset'} <= weapon_names:
        raise ValueError('Source2 viewmodel basis requires explicit known rig nodes')
    reference=(-.5,-.5,-.5,.5)
    for name in ('root_motion','weapon'):
        track=animation.get((name,'rotation'))
        if track is None or any(1-abs(sum(x*y for x,y in zip(reference,q)))>1e-7 for q in track[1]):
            raise ValueError('Unrecognized or animated export basis; no automatic correction')
    basis=pose_math.pose_matrix([0,0,0]+list(reference))
    return [[basis[j][i] if i<3 and j<3 else (1 if i==j else 0) for j in range(4)] for i in range(4)]


def inspect(model, animation_asset, name):
    animation,duration = tracks(animation_asset,name)
    parts = geometry(model)
    names = {n.get('name') for n in model.doc['nodes']}
    animated_names = {key[0] for key in animation}
    for t in (0,duration*.5,duration):
        globals_at(model,animation,t,True)
    return dict(schema=1,clip=name,durationSeconds=duration,channels=len(animation),
                skinnedPrimitives=len(parts),vertices=sum(len(p['positions']) for p in parts),
                triangles=sum(len(p['indices'])//3 for p in parts),
                weightedBones=sorted({n for p in parts for n in p['weightedBones']}),
                weightedBonesWithoutDirectTrack=sorted({n for p in parts for n in p['weightedBones']}-animated_names),
                boundAnimatedNodes=len(names&animated_names),unboundTrackNodes=len(animated_names-names),
                ignoredMaterialExtensions=model.ignored_material_extensions,
                scope='Offline named-bone diagnostic; same names are not runtime compatibility proof. Missing direct tracks may inherit parent movement. Materials not evaluated.',
                runtimeChanged=False)


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('model','animations','clip','output'):
        parser.add_argument('--'+name,required=True)
    args=parser.parse_args()
    try:
        report=inspect(Gltf.read(args.model),Gltf.read(args.animations),args.clip)
        out=Path(args.output)
        if out.exists() or out.is_symlink():
            raise ValueError('Use a new private report path')
        out.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        print(json.dumps(report))
    except (ValueError,KeyError,TypeError,OSError,struct.error) as error:
        parser.exit(1,f'Refused: {error}\n')
