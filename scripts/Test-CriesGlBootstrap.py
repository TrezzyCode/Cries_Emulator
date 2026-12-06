"""Execute OWNED managed stand-ins only. Never executes patched HD-Player."""
from pathlib import Path
import os,json,shutil,subprocess,datetime,hashlib,sys

root=Path(r'D:\Cries.prj')
build=root/'build'/(sys.argv[1] if len(sys.argv)>1 else 'gl-bootstrap-audit-v1')
out=root/'inspect'/'gl-bootstrap'/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
out.mkdir(parents=True)
protected=[Path(r'C:\Program Files\BlueStacks_bgp64\HD-Player.exe'),Path(r'C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll'),root/'runtime'/'BlueStacks_bgp64'/'Client'/'Bluestacks.exe',root/'runtime'/'BlueStacks_bgp64'/'Client'/'Cries.Desktop.dll',root/'runtime'/'BlueStacks_bgp64'/'Engine'/'UserData'/'InputMapper'/'UserFiles'/'com.axlebolt.standoff2.cfg']
def hashes():return {str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in protected}
before=hashes();results=[]
def case(name,*,flag=True,companion='valid',mode='audit-only',output_name='checkpoint.json',relative=False,existing=False):
    folder=out/name;folder.mkdir();exe=folder/'bootstrap-fixture.exe';shutil.copyfile(build/'bootstrap-fixture.exe',exe)
    if companion!='missing':
        content=(build/'payload'/'Cries.GlBootstrap.dll').read_bytes()
        if companion=='altered':content+=b'altered-owned-fixture'
        (folder/'Cries.GlBootstrap.dll').write_bytes(content)
    marker=folder/'checkpoint.json';prior=b'owned-existing-marker'
    if existing:marker.write_bytes(prior)
    manifest=folder/'manifest.json';manifest.write_text(json.dumps({'Schema':1,'Mode':mode,'OutputName':output_name}),encoding='utf-8')
    expected=existing or (flag and companion=='valid' and mode=='audit-only' and output_name=='checkpoint.json' and not relative)
    env=os.environ.copy();env.pop('CRIES_GL_BOOTSTRAP_AUDIT',None)
    if flag:env['CRIES_GL_BOOTSTRAP_AUDIT']='manifest.json' if relative else str(manifest)
    completed=subprocess.run([str(exe),str(marker),'1' if expected else '0'],cwd=folder,env=env,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,timeout=15,creationflags=subprocess.CREATE_NO_WINDOW)
    (folder/'stdout.txt').write_text(completed.stdout,encoding='utf-8');(folder/'stderr.txt').write_text(completed.stderr,encoding='utf-8')
    assert completed.returncode==0,(name,completed.returncode,completed.stderr)
    row=json.loads(completed.stdout);assert row['originalBackendRan'] and row['fixtureOnly'] and not row['nativeRendererExecuted']
    if companion in ('missing','altered') or not flag:assert not row['companionLoaded'],(name,row)
    if expected and not existing:
        audit=json.loads(marker.read_text(encoding='utf-8-sig'))
        assert audit['mode']=='audit-only' and not audit['nativeBindingPerformed'] and not audit['fovApplied']
        assert audit['callingThreadContextState']=='opengl-module-not-loaded',audit
    if existing:assert marker.read_bytes()==prior
    if output_name=='../outside.json':assert not (out/'outside.json').exists()
    results.append({'case':name,'passed':True,'details':row});print('PASS',name)

case('opt-in-audit-before-owned-backend')
case('no-opt-in-no-companion-load',flag=False)
case('missing-companion-preserves-backend',companion='missing')
case('changed-companion-hash-refused',companion='altered')
case('relative-manifest-rejected',relative=True)
case('apply-mode-rejected',mode='apply')
case('output-parent-traversal-rejected',output_name='../outside.json')
case('existing-audit-output-not-overwritten',existing=True)
player=json.loads((build/'player-patch-report.json').read_text(encoding='utf-8-sig'))
assert len(player['changedOriginalMethodTokens'])==1 and player['addedMethods']==1
assert player['assemblyIdentityPreserved'] and not player['mandatoryCompanionReference'] and not player['runtimeInstalled']
assert player['constructorCallsites']==['BlueStacks.Player.IGraphics BlueStacks.Player.Opengl::get_Graphics()']
results.append({'case':'real-player-metadata-only-patch-guards','passed':True,'details':player})
after=hashes();assert before==after
report={'utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':len(results),'results':results,'scope':'Owned managed stand-ins and real player metadata only; no real player/native execution.','runtimeInstalled':False,'nativeBindingPerformed':False,'fovApplied':False,'protectedFilesUnchanged':True,'protectedSha256':after}
(out/'report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(out/'report.json')
