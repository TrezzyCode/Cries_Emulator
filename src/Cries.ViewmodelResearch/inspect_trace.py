"""OFFLINE identity/phase candidate audit. Never connects to an emulator."""
from pathlib import Path
import argparse,json
from collections import Counter
from viewmodel_research.identity import Identity
from viewmodel_research.trace_model import records,feed,Frame

def merge(paths):
    result={}
    for path in paths:
        for e in records(path):
            if e.call in result and e!=result[e.call]:
                raise ValueError('Conflicting duplicate event '+str(e.call))
            result[e.call]=e
    return sorted(result.values(),key=lambda e:e.call)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('--build-reference-profile',action='store_true')
    a=p.parse_args();r=a.root
    paths=[r/name for name in ['identity-lifecycle.txt','link-status.txt','additional-identity-events.txt','compile-lifecycle.txt']]
    metadata=merge(paths)
    if a.build_reference_profile:
        if r.resolve().name!='host-09':
            raise ValueError('This reviewed reference-profile builder is capture09 only')
        # IDs locate a previously reviewed reference ONLY. The matcher uses no IDs.
        model=Identity()
        for e in metadata:
            if e.call>=12461524:break
            feed(model,e)
        roles={};references=[]
        for program,role in [(120,'hud'),(125,'reset'),(126,'hud'),(143,'weapon'),(144,'arms'),(145,'hud')]:
            x=model.resolve(0x18,program)
            if x is None:raise ValueError('Reference identity is not confirmed')
            context,exe=x
            prior=roles.setdefault(exe.fingerprint,role)
            assert prior==role
            references.append({'programEvidenceId':program,'role':role,'linkEvidenceCall':exe.link_call,'fingerprint':exe.fingerprint})
        (r/'role-fingerprints.json').write_text(json.dumps({'scope':'Manually reviewed capture09 reference profile, NOT an exclusive viewmodel signature or deployment allowlist','roles':roles,'references':references},indent=2),encoding='utf-8')
        print('Reference fingerprints saved; no classification performed.')
        return

    profile=json.loads((r/'role-fingerprints.json').read_text())
    windows=json.loads((r/'selected-frame-ranges.json').read_text())
    all_events=merge(paths+[r/'selected-frames.txt'])
    model=Identity();index=0;results=[]
    for window in windows:
        while index<len(all_events) and all_events[index].call<window['start']:
            feed(model,all_events[index]);index+=1
        frame=Frame(model,profile['roles'])
        while index<len(all_events) and all_events[index].call<=window['end']:
            e=all_events[index];feed(model,e);frame.observe(e);index+=1
        results.append(dict(window,**frame.finish()))
    candidates=[b for f in results for b in f['candidateBlocks']]
    assert all(not f['liveTransformAllowed'] for f in results)
    report={'scope':'Offline candidate annotations only. No rendering commands, binaries or game data changed.',
            'framesInspected':len(results),'framesWithCandidates':sum(bool(f['candidateBlocks']) for f in results),
            'candidateBlocks':len(candidates),'candidateDrawsByRole':dict(Counter(d['role'] for b in candidates for d in b['draws'])),
            'identityIssues':model.issues,'liveTransformAllowed':False,
            'limitations':['Projection and complete depth/framebuffer state not verified','Enemy/world/other-skin exclusion not accepted','Future HUD evidence is used offline; a real-time prefix decision is not implemented','No continuous reload or runtime feature acceptance'],
            'frames':results}
    (r/'identity-phase-candidates.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps({k:v for k,v in report.items() if k!='frames'},indent=2))

if __name__=='__main__':main()
