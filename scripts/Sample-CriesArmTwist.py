"""Explicit offline forearm hypothesis, not an implementation of CS constraints.

Uses standard quaternion swing/twist projection and caller-specified weights.
Inferred parameters are never admitted to the emulator; no native constraint
data, IK, clip blending or game-action synchronization is implied.
"""
import math


def close(a, b, tolerance=1e-4):
    return max(abs(a[r][c]-b[r][c]) for r in range(4) for c in range(4)) <= tolerance


def inverse_rigid(g, matrix):
    g.finite([x for row in matrix for x in row],10000)
    if any(abs(x-y)>1e-5 for x,y in zip(matrix[3],[0,0,0,1])):
        raise ValueError('Affine bind required')
    for i in range(3):
        for j in range(3):
            if abs(sum(matrix[k][i]*matrix[k][j] for k in range(3))-(i==j))>1e-4:
                raise ValueError('Rigid bind/parent required; no scale/shear retargeting')
    a=matrix
    determinant=(a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])
                 -a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])
                 +a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0]))
    if abs(determinant-1)>1e-4:
        raise ValueError('Reflected bind/parent unsupported')
    result=[[matrix[j][i] if i<3 and j<3 else (1 if i==j else 0) for j in range(4)] for i in range(4)]
    for i in range(3):result[i][3]=-sum(result[i][j]*matrix[j][3] for j in range(3))
    return result


def quaternion_product(a, b):
    x,y,z,w=a; X,Y,Z,W=b
    return (w*X+x*W+y*Z-z*Y,w*Y+y*W+z*X-x*Z,w*Z+z*W+x*Y-y*X,w*W-x*X-y*Y-z*Z)


class Sampler:
    def __init__(self, g, model, tracks, config):
        if (type(config) is not dict or set(config)!={'schema','mode','modelSha256','constraints'}
                or type(config['schema']) is not int or config['schema']!=1
                or config['mode']!='inferred-forearm-diagnostic'
                or config['modelSha256']!=model.content_sha256
                or type(config['constraints']) is not list or not 1<=len(config['constraints'])<=8):
            raise ValueError('Explicit model-pinned diagnostic hypothesis required')
        self.g,self.model,self.tracks=g,model,tracks
        self.definitions=[];self.last_time=None;self.angles={};self.external_pose_used=False
        names={n.get('name'):i for i,n in enumerate(model.doc['nodes'])}
        rest=g.globals_at(model,{},0,True)
        inverse={};weighted=set()
        for part in g.geometry(model):
            weighted.update(part['weightedBones'])
            for node,ibm in zip(part['jointNodes'],part['inverseBind']):
                if node in inverse and not close(inverse[node],ibm,1e-6):
                    raise ValueError('Inconsistent inverse binds between primitives')
                inverse[node]=ibm
        seen=set()
        for item in config['constraints']:
            if type(item) is not dict or set(item)!={'bone','target','axis','weight'}:
                raise ValueError('Explicit diagnostic twist fields required')
            bone,target=item['bone'],item['target'];axis=item['axis'];weight=item['weight']
            if (type(bone) is not str or type(target) is not str or bone==target or bone in seen
                    or bone not in names or target not in names or bone not in weighted
                    or type(axis) is not list or len(axis)!=3
                    or any(type(x) not in (float,int) or not math.isfinite(x) for x in axis)
                    or abs(sum(x*x for x in axis)-1)>1e-6
                    or type(weight) not in (float,int) or not math.isfinite(weight) or not 0<=weight<=1):
                raise ValueError('Bounded unique bone/target/axis/weight required')
            node,hand=names[bone],names[target];parent=model.parents[node]
            scale_track=tracks.get((target,'scale'))
            if (parent<0 or parent!=model.parents[hand] or model.doc['nodes'][node].get('children')
                    or any((bone,path) in tracks for path in ('translation','rotation','scale'))
                    or (target,'rotation') not in tracks
                    or scale_track and any(abs(x-1)>1e-6 for value in scale_track[1] for x in value)
                    or 'matrix' in model.doc['nodes'][hand]
                    or any(abs(x-1)>1e-6 for x in model.doc['nodes'][hand].get('scale',[1,1,1]))):
                raise ValueError('Unanimated leaf, sibling target and rigid target TRS required')
            if any(i not in inverse for i in (node,parent,hand)):
                raise ValueError('Reference joints must have inverse binds')
            for reference in (parent,hand):
                if not close(g.pose_math.multiply(rest[reference],inverse[reference]),g.IDENTITY):
                    raise ValueError('Reference rest/bind disagreement; no automatic retargeting')
            parent_inverse=inverse_rigid(g,rest[parent])
            local=g.pose_math.multiply(parent_inverse,inverse_rigid(g,inverse[node]))
            inverse_rigid(g,local)
            rest_rotation=g.unit(model.doc['nodes'][hand].get('rotation',[0,0,0,1]))
            self.definitions.append(dict(node=node,parent=parent,bone=bone,target=target,axis=tuple(axis),
                                         weight=weight,bind_local=local,rest_rotation=rest_rotation))
            seen.add(bone)

    def globals_at(self, time):
        rotations={d['target']:self.g.sample(self.tracks[(d['target'],'rotation')],time,True) for d in self.definitions}
        return self.apply_world(time,self.g.globals_at(self.model,self.tracks,time,True),rotations)

    def pose_globals_at(self,time,pose):
        names={n.get('name'):i for i,n in enumerate(self.model.doc['nodes'])}
        world=self.g.world_from_pose(self.model,pose)
        rotations={d['target']:pose[names[d['target']]]['rotation'] for d in self.definitions}
        result=self.apply_world(time,world,rotations)
        self.external_pose_used=True
        return result

    def apply_world(self,time,world,rotations):
        if (type(time) not in (float,int) or not math.isfinite(time) or not 0<=time<=600
                or self.last_time is not None and time<self.last_time):
            raise ValueError('Monotonic bounded offline sampling required; new sampler per clip')
        g=self.g;angles={}
        for definition in self.definitions:
            node,parent=definition['node'],definition['parent'];axis=definition['axis']
            inverse_rigid(g,world[parent])
            rest=definition['rest_rotation']
            current=g.unit(rotations[definition['target']])
            delta=quaternion_product(current,(-rest[0],-rest[1],-rest[2],rest[3]))
            projected=sum(a*b for a,b in zip(delta[:3],axis))
            if projected*projected+delta[3]*delta[3]<1e-10:
                raise ValueError('Undefined twist at perpendicular half-turn; no fabricated pose')
            angle=(2*math.atan2(projected,delta[3])+math.pi)%(2*math.pi)-math.pi
            if node in self.angles:
                angle=self.angles[node]+(angle-self.angles[node]+math.pi)%(2*math.pi)-math.pi
            angles[node]=angle
            weighted=angle*definition['weight']
            quaternion=[a*math.sin(weighted*.5) for a in axis]+[math.cos(weighted*.5)]
            rotation=g.pose_math.pose_matrix([0,0,0]+quaternion)
            local=[row[:] for row in definition['bind_local']]
            for r in range(3):
                for c in range(3):
                    local[r][c]=sum(rotation[r][k]*definition['bind_local'][k][c] for k in range(3))
            world[node]=g.pose_math.multiply(world[parent],local)
        self.angles=angles;self.last_time=time
        return world

    def report(self):
        return dict(mode='inferred-forearm-diagnostic',modelSha256=self.model.content_sha256,
                    constraints=[dict(bone=d['bone'],target=d['target'],axis=d['axis'],weight=d['weight']) for d in self.definitions],
                    sourceNativeConstraintList=False,clipBlending=False,externalPoseInputs=self.external_pose_used,runtimeChanged=False)
