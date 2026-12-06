"""Explain the fixed-rectangle HUD difference using native pre/post-HUD FBOs."""
from pathlib import Path
import hashlib,json
import numpy as np
from PIL import Image

r=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-09')
names=['knife-original-0012462046.png','knife-original-0012462213.png',
       'knife-proof-0012462046.png','knife-proof-0012462213.png']
a,b,c,d=[np.asarray(Image.open(r/name).convert('RGB'),dtype=np.float64) for name in names]
assert a.shape==b.shape==c.shape==d.shape==(1024,1280,3)
back,final=c-a,d-b
coverage=np.any(a!=b,axis=2)
changed=np.any(back!=0,axis=2)
dot=np.sum(back*back,axis=2)
q=np.divide(np.sum(back*final,axis=2),dot,out=np.zeros_like(dot),where=dot>0)
error=np.max(np.abs(final-q[:,:,None]*back),axis=2)
active=coverage&changed
same=coverage&~changed
assert same.any() and active.any()
commands=(r/'knife-original-commands.txt').read_bytes()==(r/'knife-proof-commands.txt').read_bytes()
report={'sameBackgroundHudPixels':int(same.sum()),
        'sameBackgroundHudPixelsIdentical':bool(np.all(b[same]==d[same])),
        'changedBackgroundHudPixels':int(active.sum()),
        'alphaBlendMaxResidualRGB':float(error[active].max()),
        'alphaBlendOutOfRangePixels':int(((q<-.01)|(q>1.01))[active].sum()),
        'alphaBlendResidualOver2Pixels':int((error[active]>2).sum()),
        'commandsIdentical':commands,
        'sourceImageSha256':{name:hashlib.sha256((r/name).read_bytes()).hexdigest() for name in names},
        'scope':'One native knife frame. The entire fixed final-image HUD rectangle need not match when its knife background moves; retain the initial rectangle failure in the earlier report.'}
report['passed']=commands and report['sameBackgroundHudPixelsIdentical'] and report['alphaBlendOutOfRangePixels']==0 and report['alphaBlendResidualOver2Pixels']==0
(r/'knife-hud-background-audit.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report,indent=2))
assert report['passed'], 'HUD compositing difference remains unexplained'
