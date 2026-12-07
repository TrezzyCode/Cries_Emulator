"""OFFLINE prefix-only pose replay; no action recognition or runtime commands.

The reference is a previously completed trajectory. Query frames are consumed in
order, with no query segmentation, future samples or backwards path correction.
Matching a pose path cannot establish the semantic action that produced it.
"""
import argparse
import importlib.util
import json
import math
from pathlib import Path
import statistics

spec=importlib.util.spec_from_file_location('trajectory',Path(__file__).with_name('Match-CriesPoseTrajectory.py'))
t=importlib.util.module_from_spec(spec);spec.loader.exec_module(t)


class PrefixStudy:
    """Bounded research hypotheses, deliberately disconnected from the runtime."""
    def __init__(self,reference):
        cut=t.segment(reference)
        self.frames=cut['frames']
        if not 8<=len(self.frames)<=256:raise ValueError('Bounded reference required')
        self.times=[(f['tick']-self.frames[0]['tick'])/1000 for f in self.frames]
        self.duration=self.times[-1]
        self.step=statistics.median(b-a for a,b in zip(self.times,self.times[1:]))
        if self.duration<=0 or self.step<=0:raise ValueError('Ordered reference required')
        self.base=[sum(f['feature'][i] for f in self.frames[:2])/2 for i in range(48)]
        info=t.summary(reference)
        self.departure=max(.02,6*max(info['prefixSpread'],info['suffixSpread']))
        self.tolerance=max(.012,6*max(info['prefixSpread'],info['suffixSpread']),.15*info['peakDistanceFromStart'])
        self.slack=max(.002,3*max(info['prefixSpread'],info['suffixSpread']),.02*info['peakDistanceFromStart'])
        prefix=[]
        for i,f in enumerate(self.frames):
            if t.rms(f['feature'],self.base)>self.departure:break
            prefix.append(i)
        if not prefix or len(prefix)==len(self.frames):raise ValueError('Distinct reference departure required')
        self.initial=prefix
        self.origin=self.times[prefix[-1]]
        self.reset();self.last_tick=None;self.rows=0

    def reset(self):
        self.states={};self.neutral=0;self.anchor=None;self.started=None

    def feed(self,frame):
        tick,feature=frame.get('tick'),frame.get('feature')
        if (type(tick) is not int or tick<=0 or type(feature) is not list or len(feature)!=48
                or any(type(x) not in (float,int) or not math.isfinite(x) or abs(x)>1000000 for x in feature)):
            raise ValueError('Finite bounded chronological feature required')
        if self.rows>=256 or self.last_tick is not None and tick<=self.last_tick:
            raise ValueError('Bounded strictly increasing query required')
        self.rows+=1
        row=dict(tick=tick,state='unarmed',phaseInterval=None,compatibleEnd=False,
                 semanticActionAccepted=False,runtimeCommandProduced=False)
        previous=self.last_tick;self.last_tick=tick
        if previous is not None and tick-previous>700:
            self.reset();row['state']='gap-reset';return row
        distance=t.rms(feature,self.base)
        if not self.states:
            if distance<=self.departure:
                self.neutral+=1;self.anchor=tick
                row['state']='neutral' if self.neutral>=2 else 'arming'
                return row
            if self.neutral<2 or previous is None:
                self.neutral=0;return row
            # Only prefix-neutral states may seed a new excursion. It cannot
            # jump directly to an arbitrary matching pose in the reference.
            self.states={j:0.0 for j in self.initial}
            self.started=self.anchor;self.observations=0
        elapsed=(tick-self.started)/1000
        if elapsed>2*self.duration+2*self.step:
            self.reset();row['state']='expired';return row
        dt=(tick-previous)/1000
        states={};local={}
        for k,target in enumerate(self.frames):
            age=self.times[k]-self.origin
            if not .5*elapsed-self.step<=age<=2*elapsed+self.step:continue
            error=t.rms(feature,target['feature'])
            if error>self.tolerance:continue
            choices=[cost for j,cost in self.states.items() if j<=k
                     and max(0,.5*dt-.5*self.step)<=self.times[k]-self.times[j]<=2*dt+.5*self.step]
            if choices:states[k]=min(choices)+error*error;local[k]=error
        self.observations+=1
        states={k:cost for k,cost in states.items() if math.sqrt(cost/self.observations)<=self.tolerance}
        if not states:
            self.reset();row['state']='mismatch';return row
        self.states=states
        best=min(math.sqrt(cost/self.observations) for cost in states.values())
        plausible=[k for k,cost in states.items() if math.sqrt(cost/self.observations)<=best+self.slack]
        low,high=min(self.times[k] for k in plausible)/self.duration,max(self.times[k] for k in plausible)/self.duration
        row.update(state='ambiguous' if high-low>.2 else 'compatible-prefix',phaseInterval=[low,high],
                   hypotheses=len(states),prefixRms=best,localRms=min(local[k] for k in plausible),
                   observationCount=self.observations)
        if (len(self.frames)-1 in plausible and self.observations>=5 and distance<=self.departure):
            row.update(state='compatible-end',compatibleEnd=True)
            self.reset();self.neutral=1;self.anchor=tick
        return row


def replay(reference,query):
    if reference['definition']!=query['definition']:raise ValueError('Explicit same sampled correspondence required')
    study=PrefixStudy(reference)
    rows=[study.feed(f) for f in query['frames']]
    count={}
    for row in rows:count[row['state']]=count.get(row['state'],0)+1
    return dict(schema=1,rows=rows,stateCounts=count,compatibleEndCount=sum(row['compatibleEnd'] for row in rows),
                queryLookaheadFrames=0,posthocQuerySegmentation=False,acceptedAction=False,phaseCommandsProduced=False,
                runtimeChanged=False,scope='Prefix-only research replay; pose-path compatibility does not identify an action',
                researchParameters=dict(featureTolerance=study.tolerance,departureThreshold=study.departure,
                    referenceMedianStepSeconds=study.step,speedRange=[.5,2],referenceFrames=len(study.frames)))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('reference','query','output'):p.add_argument('--'+name,required=True)
    p.add_argument('--reference-coverage');p.add_argument('--query-coverage');args=p.parse_args()
    try:
        out=Path(args.output)
        if out.exists() or out.is_symlink():raise ValueError('Fresh private output required')
        a=t.load_capture(args.reference);b=t.load_capture(args.query)
        reference=t.extract(a);query=t.extract(b,reference['definition'])
        report=replay(reference,query)
        report.update(referenceCoverage=t.coverage(args.reference_coverage,a),queryCoverage=t.coverage(args.query_coverage,b),
                      actionValidationPassed=False)
        out.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        print(json.dumps({k:v for k,v in report.items() if k!='rows'}))
    except (ValueError,KeyError,TypeError,OSError,OverflowError,ZeroDivisionError) as error:p.exit(1,f'Refused: {error}\n')
