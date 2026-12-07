"""OFFLINE trajectory comparison, never a game-action or live replacement gate.

Eight submitted arm points per reviewed draw are mapped into a selected rigid
weapon's local frame. Global camera/world motion cancels only when the supplied
draws really share that coordinate system. This is a checked correspondence
hypothesis, not immutable mesh identity, native bone recovery or action truth.
"""
import argparse
import hashlib
import importlib.util
import json
import math
from pathlib import Path

spec=importlib.util.spec_from_file_location('pose_review',Path(__file__).with_name('Analyze-CriesPoseSamples.py'))
review=importlib.util.module_from_spec(spec);spec.loader.exec_module(review)


def selector(draw):
    pose=draw['pose']
    return dict(role=draw['role'],count=draw['count'],indexed=draw['indexed'],vertex=draw['vertexSourceSha256'],
                fragment=draw['fragmentSourceSha256'],indices=pose['indices'],stride=pose['positionStride'],relative=pose['positionRelativeOffset'])


def inverse(matrix):
    a=[[matrix[r+4*c] for c in range(3)] for r in range(3)]
    cofactor=[[a[(r+1)%3][(c+1)%3]*a[(r+2)%3][(c+2)%3]-a[(r+1)%3][(c+2)%3]*a[(r+2)%3][(c+1)%3] for c in range(3)] for r in range(3)]
    det=sum(a[0][i]*cofactor[0][i] for i in range(3))
    if not math.isfinite(det) or abs(det)<1e-12:raise ValueError('Singular weapon frame')
    result=[[cofactor[c][r]/det for c in range(3)] for r in range(3)]
    condition=max(sum(abs(x) for x in row) for row in a)*max(sum(abs(x) for x in row) for row in result)
    if not math.isfinite(condition) or condition>10000:raise ValueError('Ill-conditioned weapon frame')
    return result,[matrix[12],matrix[13],matrix[14]]


def transform(matrix,point):
    return [sum(matrix[r+4*c]*point[c] for c in range(3))+matrix[12+r] for r in range(3)]


def rms(a,b):return math.sqrt(sum((x-y)**2 for x,y in zip(a,b))/len(a))


def extract(cohorts,definition=None):
    review.analyze(cohorts)
    first=next((c for c in cohorts if sum(d['role']==2 and d['pose']['valid'] for d in c['draws'])==2
                and any(d['role']==1 and d['pose']['valid'] for d in c['draws'])),None)
    if first is None:raise ValueError('Two arm submissions and a valid weapon submission required')
    actor=[first['nativePid'],first['contextGeneration'],first['shareGroup']]
    if definition is None:
        # This selection is only an offline research default, never runtime admission.
        body=max((d for d in first['draws'] if d['role']==1 and d['pose']['valid']),key=lambda d:d['count'])
        arms=sorted((d for d in first['draws'] if d['role']==2 and d['pose']['valid']),key=lambda d:-d['count'])
        points=body['pose']['points'];scale=max(math.dist(p,q) for p in points for q in points)
        if not 1e-6<scale<1000000:raise ValueError('Degenerate sampled weapon extent')
        definition=dict(schema=1,scope='Offline correspondence only',actor=actor,weapon=selector(body),arms=[selector(d) for d in arms],weaponPoints=points,scale=scale)
    if (type(definition) is not dict or set(definition)!={'schema','scope','actor','weapon','arms','weaponPoints','scale'}
            or definition['schema']!=1 or definition['actor']!=actor or len(definition['arms'])!=2
            or type(definition['scale']) not in (int,float) or not math.isfinite(definition['scale']) or not 1e-6<definition['scale']<1000000):
        raise ValueError('Explicit same-actor correspondence definition required')
    review.values([x for p in definition['weaponPoints'] for x in review.values(p,3)],24)
    frames=[];missing=0
    for cohort in cohorts:
        selected=[]
        for wanted in [definition['weapon']]+definition['arms']:
            candidates=[d for d in cohort['draws'] if d['pose']['valid'] and selector(d)==wanted]
            if len(candidates)>1:raise ValueError('Ambiguous matching submitted draw')
            selected.append(candidates[0] if candidates else None)
        if any(d is None for d in selected):missing+=1;continue
        body,*arms=selected
        if max(abs(x-y) for p,q in zip(body['pose']['points'],definition['weaponPoints']) for x,y in zip(p,q))>1e-6:
            raise ValueError('Sampled weapon geometry changed; cannot assume correspondence')
        inv,translation=inverse(body['pose']['objectToWorldColumns']);features=[]
        for arm in arms:
            for point in arm['pose']['points']:
                world=transform(arm['pose']['objectToWorldColumns'],point)
                features.extend(sum(inv[r][c]*(world[c]-translation[c]) for c in range(3))/definition['scale'] for r in range(3))
        if any(not math.isfinite(x) or abs(x)>1000000 for x in features):raise ValueError('Unbounded local feature')
        frames.append(dict(tick=max(d['tick'] for d in selected),feature=features))
    if len(frames)<8:raise ValueError('Insufficient complete sampled cohorts')
    gaps=[b['tick']-a['tick'] for a,b in zip(frames,frames[1:])]
    if any(g<=0 or g>700 for g in gaps):raise ValueError('Incomplete/nonmonotonic sampled trajectory')
    return dict(schema=1,definition=definition,frames=frames,omittedCohorts=missing,coordinateSpace='Arm sample positions in selected weapon local frame / sampled weapon extent',actionEvidence=False)


def summary(track):
    frames=track['frames'];n=len(frames);edge=min(5,max(2,n//8))
    start=[sum(f['feature'][i] for f in frames[:edge])/edge for i in range(48)]
    end=[sum(f['feature'][i] for f in frames[-edge:])/edge for i in range(48)]
    prefix=max(rms(start,f['feature']) for f in frames[:edge]);suffix=max(rms(end,f['feature']) for f in frames[-edge:])
    curve=[dict(tick=f['tick'],seconds=(f['tick']-frames[0]['tick'])/1000,distanceFromStart=rms(start,f['feature'])) for f in frames]
    noise=max(prefix,suffix,1e-6);peak=max(v['distanceFromStart'] for v in curve);returned=rms(start,end)
    return dict(frames=n,durationSeconds=(frames[-1]['tick']-frames[0]['tick'])/1000,prefixSpread=prefix,suffixSpread=suffix,
        peakDistanceFromStart=peak,endDistanceFromStart=returned,signalToEdgeSpread=peak/noise,
        # Diagnostics only. A compatible return does not prove action completion.
        returnCompatible=returned<=max(.02,noise*4),largeExcursion=peak>=max(.04,noise*8),
        actionPhaseIdentified=False,curve=curve)


def segment(track):
    result=summary(track)
    if not result['largeExcursion'] or not result['returnCompatible']:
        raise ValueError('A full large excursion returning to the starting pose is required')
    threshold=max(.02,4*max(result['prefixSpread'],result['suffixSpread']))
    moving=[i for i,row in enumerate(result['curve']) if row['distanceFromStart']>threshold]
    if len(moving)<5:raise ValueError('Too few motion samples')
    # Independent captures may contain different amounts of user waiting.
    # Omit waiting only after confirming both stable endpoints are present.
    first,last=moving[0],moving[-1]
    if first<2 or last>len(track['frames'])-3:raise ValueError('Truncated motion boundaries')
    if any(b-a>3 for a,b in zip(moving,moving[1:])):raise ValueError('Multiple separated excursions')
    start,end=first-2,last+3
    return dict(track,sampledRange=[start,end],frames=track['frames'][start:end],segmentation=dict(threshold=threshold,
        firstMotionTick=track['frames'][first]['tick'],lastMotionTick=track['frames'][last]['tick'],semanticActionConfirmed=False))


def align(reference,query):
    if reference['definition']!=query['definition']:raise ValueError('Different sampled correspondence definitions')
    a,b=reference['frames'],query['frames'];n,m=len(a),len(b)
    if not 8<=n<=256 or not 8<=m<=256:raise ValueError('Bounded trajectory lengths required')
    if len({tuple(f['feature']) for f in a})<3 or len({tuple(f['feature']) for f in b})<3:
        raise ValueError('Constant trajectory cannot establish motion-phase correspondence')
    durationA=a[-1]['tick']-a[0]['tick'];durationB=b[-1]['tick']-b[0]['tick']
    if not .5<=durationB/durationA<=2:raise ValueError('Duration mismatch')
    # Endpoint-constrained, bounded-band DTW. Comparison is offline and does not
    # generate runtime phase commands. Local cells use squared feature RMS.
    cost={(-1,-1):0.0};parents={};band=max(3,math.ceil(max(n,m)*.2))
    for i in range(n):
        center=i*(m-1)/(n-1)
        for j in range(max(0,math.floor(center-band)),min(m,math.ceil(center+band)+1)):
            choices=[(cost.get((i-1,j-1),math.inf),(i-1,j-1)),
                     (cost.get((i-1,j),math.inf)+.0001,(i-1,j)),(cost.get((i,j-1),math.inf)+.0001,(i,j-1))]
            best,parent=min(choices,key=lambda z:z[0])
            if math.isfinite(best):cost[i,j]=best+rms(a[i]['feature'],b[j]['feature'])**2;parents[i,j]=parent
    if (n-1,m-1) not in parents:raise ValueError('No bounded sequence alignment')
    path=[];position=(n-1,m-1)
    while position!=(-1,-1):
        path.append(position);position=parents[position]
    path.reverse();errors=[rms(a[i]['feature'],b[j]['feature']) for i,j in path]
    query_motion=max(rms(b[0]['feature'],f['feature']) for f in b)
    ambiguity=[]
    for j,frame in enumerate(b):
        distances=[rms(f['feature'],frame['feature']) for f in a];best=min(distances)
        close=[i for i,error in enumerate(distances) if error<=max(.003,best*1.1)]
        spread=(max(close)-min(close))/(n-1)
        if spread>.25:ambiguity.append(dict(query=j,plausibleReferencePhaseSpread=spread))
    return dict(schema=1,path=[dict(reference=i,query=j,referenceSeconds=(a[i]['tick']-a[0]['tick'])/1000,querySeconds=(b[j]['tick']-b[0]['tick'])/1000,error=error) for (i,j),error in zip(path,errors)],
        rmsError=math.sqrt(sum(e*e for e in errors)/len(errors)),maxError=max(errors),queryMotion=query_motion,
        relativeError=math.sqrt(sum(e*e for e in errors)/len(errors))/max(query_motion,1e-9),
        ambiguousQueryFrames=ambiguity,
        acceptedAction=False,phaseCommandsProduced=False,scope='Offline sequence similarity only; requires separate held-out actions and negative controls')


def load_capture(path):
    path=Path(path);files=sorted(path.glob('cohort-*.json'))
    if path.is_symlink() or not path.is_dir() or not 1<=len(files)<=256:raise ValueError('Ordinary bounded cohort directory required')
    result=[]
    for file in files:
        if file.is_symlink() or file.stat().st_size>1024*1024:raise ValueError('Cohort size/reparse boundary')
        result.append(json.loads(file.read_text(encoding='utf-8-sig')))
    return result


def coverage(path,cohorts):
    if path is None:return dict(provided=False,acceptableForForegroundValidation=False)
    file=Path(path)
    if file.is_symlink() or file.stat().st_size>65536:raise ValueError('Coverage evidence file budget')
    record=json.loads(file.read_text(encoding='utf-8-sig'));result=record.get('result',{})
    if (record.get('request')!=cohorts[0]['request'] or record.get('nativePid')!=cohorts[0]['nativePid']
            or result.get('request')!=record['request'] or type(record.get('foregroundFraction')) not in (float,int)
            or not math.isfinite(record['foregroundFraction']) or not 0<=record['foregroundFraction']<=1):
        raise ValueError('Coverage request/native provenance mismatch')
    return dict(provided=True,foregroundFraction=record['foregroundFraction'],status=record.get('status'),profilesPreserved=record.get('profilesPreserved') is True,
        acceptableForForegroundValidation=record.get('status')=='completed-foreground' and record['foregroundFraction']>=.95 and record.get('profilesPreserved') is True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',required=True);p.add_argument('--query');p.add_argument('--reference-coverage');p.add_argument('--query-coverage');p.add_argument('--output',required=True);args=p.parse_args()
    try:
        out=Path(args.output)
        if out.exists() or out.is_symlink():raise ValueError('New private output file required')
        reference_cohorts=load_capture(args.reference);reference=extract(reference_cohorts)
        report=dict(schema=1,reference=reference,referenceSummary=summary(reference),referenceCoverage=coverage(args.reference_coverage,reference_cohorts),actionClassifier=False,runtimeChanged=False)
        if args.query:
            query_cohorts=load_capture(args.query);query=extract(query_cohorts,reference['definition'])
            report.update(query=query,querySummary=summary(query),queryCoverage=coverage(args.query_coverage,query_cohorts),comparison=align(segment(reference),segment(query)),
                          foregroundHeldoutValidation=report['referenceCoverage']['acceptableForForegroundValidation'] and coverage(args.query_coverage,query_cohorts)['acceptableForForegroundValidation'])
        out.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        print(json.dumps(dict(referenceSummary=report['referenceSummary']|{'curve':'private output'},comparison={k:v for k,v in report.get('comparison',{}).items() if k!='path'},runtimeChanged=False)))
    except (ValueError,KeyError,TypeError,OSError,OverflowError,ZeroDivisionError) as error:p.exit(1,f'Refused: {error}\n')
