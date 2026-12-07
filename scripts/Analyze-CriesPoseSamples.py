"""Offline review of explicit private pose samples; never infers action labels."""
from collections import Counter,defaultdict
import argparse
import hashlib
import json
import math
from pathlib import Path


def values(items,count,bound=1000000):
    if type(items) is not list or len(items)!=count or any(type(v) not in (int,float) or not math.isfinite(v) or abs(v)>bound for v in items):
        raise ValueError('Bounded finite sample vector required')
    return items


def analyze(cohorts):
    if not 1<=len(cohorts)<=256:raise ValueError('Cohort budget')
    streams=defaultdict(list);refusals=Counter();request=actor=None;lastOrdinal=0;lastTime=0;records=validCount=unsampled=0
    for cohort in cohorts:
        if (cohort.get('schema')!=2 or cohort.get('actionEvidence') is not False or cohort.get('completeFrameCoverage') is not False
                or type(cohort.get('draws')) is not list or not 1<=len(cohort['draws'])<=64 or cohort.get('count')!=len(cohort['draws'])):
            raise ValueError('Explicit bounded partial pose cohort required')
        identity=(cohort['nativePid'],cohort['contextGeneration'],cohort['shareGroup'])
        if request is None:request=cohort['request'];actor=identity
        if (cohort['request']!=request or identity!=actor or not lastOrdinal<cohort['ordinal']<=256
                or not lastTime<=cohort['started']<=cohort['ended']<cohort['deadline']
                or not 0<cohort['scene']<cohort['reset']<cohort['firstDraw']<=cohort['lastDraw']):
            raise ValueError('Mixed actor/request or invalid cohort order')
        lastOrdinal=cohort['ordinal'];lastTime=cohort['started'];drawOrder=0;occurrence=Counter()
        for draw in cohort['draws']:
            records+=1;pose=draw.get('pose')
            if (draw['role'] not in (1,2) or draw['mode']!=4 or draw['count']<3 or draw['count']%3
                    or not drawOrder<draw['draw'] or not cohort['firstDraw']<=draw['draw']<=cohort['lastDraw']
                    or not cohort['started']<=draw['tick']<=cohort['ended']):raise ValueError('Draw order/state')
            drawOrder=draw['draw']
            for key in ('vertexSourceSha256','fragmentSourceSha256'):
                digest=draw[key]
                if type(digest) is not str or len(digest)!=64 or any(c not in '0123456789abcdef' for c in digest):raise ValueError('Source digest')
            base=(draw['role'],draw['count'],draw['vertexSourceSha256'],draw['fragmentSourceSha256'])
            ordinal=occurrence[base];occurrence[base]+=1
            if type(pose) is not dict or type(pose.get('valid')) is not bool:raise ValueError('Pose status required')
            if not pose['valid']:
                reason=pose.get('reason');attempted=pose.get('attempted')
                if type(reason) is not int or not 0<=reason<=7 or type(attempted) is not bool or attempted!=(reason!=0):raise ValueError('Explicit unattempted/refused pose status')
                if attempted:refusals[str(reason)]+=1
                else:unsampled+=1
                continue
            if pose.get('samples')!=8 or pose.get('reason')!=0 or pose.get('attempted') is not True:raise ValueError('Pose count/status')
            indices=values(pose['indices'],8,4294967295)
            if any(type(i) is not int or i<0 for i in indices):raise ValueError('Unsigned source indices')
            if type(pose['points']) is not list or len(pose['points'])!=8:raise ValueError('Point count')
            points=[values(p,3) for p in pose['points']];world=values(pose['objectToWorldColumns'],16)
            if max(abs(world[i]) for i in (3,7,11))>1e-5 or abs(world[15]-1)>1e-5:raise ValueError('Affine object transform')
            values(draw['candidateMatrix'],16)
            transformed=[[sum(world[r+4*c]*p[c] for c in range(3))+world[r+12] for r in range(3)] for p in points]
            distances=[math.dist(points[i],points[j]) for i in range(8) for j in range(i+1,8)]
            # This partition is only a within-request correspondence hypothesis.
            # Even matching layout/count/sample indices is not immutable mesh ID.
            key=base+(ordinal,tuple(indices),pose['positionStride'],pose['positionRelativeOffset'])
            streams[key].append(dict(tick=draw['tick'],points=points,world=world,transformed=transformed,distances=distances))
            validCount+=1
    summaries=[]
    for key,frames in streams.items():
        origin=frames[0];localSteps=[];worldSteps=[];shapeSteps=[];objectSteps=[]
        for a,b in zip(frames,frames[1:]):
            localSteps.append(math.sqrt(sum((x-y)**2 for p,q in zip(a['points'],b['points']) for x,y in zip(p,q))/24))
            worldSteps.append(math.sqrt(sum((x-y)**2 for p,q in zip(a['transformed'],b['transformed']) for x,y in zip(p,q))/24))
            shapeSteps.append(max(abs(x-y) for x,y in zip(a['distances'],b['distances'])))
            objectSteps.append(max(abs(x-y) for x,y in zip(a['world'],b['world'])))
        summaries.append(dict(role=key[0],indexCount=key[1],vertexSourceSha256=key[2],fragmentSourceSha256=key[3],
            occurrence=key[4],correspondenceDigest=hashlib.sha256(json.dumps(key).encode()).hexdigest(),samples=len(frames),
            firstTick=frames[0]['tick'],lastTick=frames[-1]['tick'],
            uniquePointSets=len({tuple(x for p in f['points'] for x in p) for f in frames}),
            uniqueObjectMatrices=len({tuple(f['world']) for f in frames}),
            maxAdjacentPositionRms=max(localSteps,default=0),maxAdjacentWorldPositionRms=max(worldSteps,default=0),
            maxAdjacentPairDistanceChange=max(shapeSteps,default=0),maxAdjacentObjectMatrixChange=max(objectSteps,default=0),
            peakPositionRmsFromFirst=max((math.sqrt(sum((x-y)**2 for p,q in zip(origin['points'],f['points']) for x,y in zip(p,q))/24) for f in frames),default=0),
            samplesByTime=[dict(tick=f['tick'],positionRmsFromFirst=math.sqrt(sum((x-y)**2 for p,q in zip(origin['points'],f['points']) for x,y in zip(p,q))/24),pairDistanceChangeFromFirst=max(abs(x-y) for x,y in zip(origin['distances'],f['distances']))) for f in frames]))
    return dict(schema=1,cohorts=len(cohorts),drawRecords=records,validPoseRecords=validCount,unsampledRecords=unsampled,refusals=dict(refusals),streams=summaries,
        units='Submitted shader coordinate units; not assumed metres',actionLabelsInferred=False,immutableMeshIdentity=False,
        completeGeometry=False,frameRateBenchmark=False,scope='Within-request sample correspondence and motion evidence only; constant samples do not prove a static whole mesh')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--capture',required=True);p.add_argument('--output',required=True);args=p.parse_args()
    try:
        root=Path(args.capture);out=Path(args.output)
        if root.is_symlink() or not root.is_dir() or out.exists() or out.is_symlink():raise ValueError('Ordinary capture and new output file required')
        files=sorted(root.glob('cohort-*.json'))
        if not 1<=len(files)<=256:raise ValueError('Capture file budget')
        cohorts=[]
        for file in files:
            if file.is_symlink() or file.stat().st_size>1024*1024:raise ValueError('Cohort file bounds')
            cohorts.append(json.loads(file.read_text(encoding='utf-8-sig')))
        report=analyze(cohorts);out.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        print(json.dumps({k:report[k] for k in ('cohorts','drawRecords','validPoseRecords','unsampledRecords','refusals','actionLabelsInferred')}))
    except (ValueError,KeyError,TypeError,OSError,OverflowError) as error:p.exit(1,f'Refused: {error}\n')
