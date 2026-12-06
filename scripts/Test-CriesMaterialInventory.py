"""Owned diagnostic fixtures: no installed process or game capture is accessed."""
import hashlib
import importlib.util
import json
from pathlib import Path
import tempfile

spec = importlib.util.spec_from_file_location('inventory', Path(__file__).with_name('Analyze-CriesMaterialInventory.py'))
inventory = importlib.util.module_from_spec(spec)
spec.loader.exec_module(inventory)
checks = 0

def check(condition):
    global checks
    assert condition
    checks += 1

def reject(action):
    try:
        action()
    except ValueError:
        check(True)
        return
    raise AssertionError('Invalid fixture was accepted')

with tempfile.TemporaryDirectory(prefix='cries-material-inventory-') as folder:
    root = Path(folder)
    source = b'// texture(comment)\nvoid main(){ vec4 x=texture(s,uv); }'
    digest = hashlib.sha256(source).hexdigest()
    (root / (digest+'.glsl')).write_bytes(source)
    sample = 'a'*64
    name = f'texture-{sample}-1x1.rgba'
    (root/name).write_bytes(bytes((255,255,255,255)))
    texture = dict(previewWidth=1,previewHeight=1,baseWidth=32,baseHeight=32,bytes=4,
                   preview=name,sampledMipSha256=sample,program=4,texture=5,level=0,unit=0,
                   blendSource=770,blendDestination=1)
    row = dict(kind=8,pid=10,context=20,vertex=digest,fragment=digest,texture=texture)
    events = root/'program-events.jsonl'
    def write(rows):events.write_text('\n'.join(json.dumps(r) for r in rows),encoding='utf-8')
    write([row,row])
    result = inventory.analyze(root)
    check(result['captureObservations']==2 and result['uniqueMaterialRecords']==1)
    check(result['uniqueSampledTextures']==1 and result['entries'][0]['filterPermitted'] is False)
    check(result['gameDrawsSkipped']==0 and result['sourceFamilies'][0]['fragmentSource']['lexicalTextureCalls']==1)
    other = json.loads(json.dumps(row));other['texture']['blendDestination']=771
    write([row,other]);result=inventory.analyze(root)
    check(result['uniqueMaterialRecords']==2 and result['uniqueSampledTextures']==1)
    check(result['sourceFamilies'][0]['sharedAcrossEntries'] is True)
    bad = json.loads(json.dumps(row));bad['texture']['preview']='../outside.rgba';write([bad])
    reject(lambda:inventory.analyze(root))
    bad = json.loads(json.dumps(row));bad['texture']['bytes']=8;write([bad])
    reject(lambda:inventory.analyze(root))
    write([row]);(root/name).write_bytes(b'123')
    reject(lambda:inventory.analyze(root))
    (root/name).write_bytes(b'1234');(root/(digest+'.glsl')).write_bytes(b'changed source')
    reject(lambda:inventory.analyze(root))
    (root/(digest+'.glsl')).write_bytes(source)
    bad = json.loads(json.dumps(row));bad['context']='instruction';write([bad])
    reject(lambda:inventory.analyze(root))
print(json.dumps({'passed':checks,'scope':'Owned stream dedup/state distinctions, conservative admission, path/size/hash/actor boundaries; no renderer or FPS test'}))
