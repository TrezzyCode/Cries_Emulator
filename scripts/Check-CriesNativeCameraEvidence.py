"""Check the shared native camera inspector against existing JSON, never a new trace."""
from pathlib import Path
import ctypes as C
import json,math,sys,re,hashlib

root=Path(r'D:\Cries.prj')
output=Path(sys.argv[1])
build_name=sys.argv[2] if len(sys.argv)>2 else 'native-viewmodel-observer-v1'
assert re.fullmatch(r'[A-Za-z0-9._-]+',build_name),'Invalid build name'
library_path=root/'build'/build_name/'Cries.Viewmodel.Observer.dll'
library=C.CDLL(str(library_path))
inspect=library.CriesViewmodelInspectCamera
inspect.argtypes=[C.POINTER(C.c_float),C.POINTER(C.c_double),C.POINTER(C.c_double)]
inspect.restype=C.c_int
def read(columns):
    matrix=(C.c_float*16)(*(n for col in columns for n in col))
    focal=(C.c_double*2)();center=(C.c_double*3)()
    assert inspect(matrix,focal,center)==1,'Native perspective inspection rejected recorded matrix'
    return list(focal),list(center)

captures=root/'inspect'/'renderer-feasibility'/'capture-20261203'
paths=[('host-04',captures/'host-04'/'identity-audit'/'camera-prefix-evidence.json'),('host-06',captures/'host-06'/'identity-audit'/'camera-prefix-evidence.json'),('host-09',captures/'host-09'/'camera-prefix-evidence.json')]
results=[];all_rows=[]
for name,path in paths:
    data=json.loads(path.read_text(encoding='utf-8-sig'));rows=[]
    for row in data['rows']:
        if not row.get('sceneSnapshot') or not row.get('matrixSnapshot'):continue
        scene,origin_a=read(row['sceneSnapshot']['columns']);model,origin_b=read(row['matrixSnapshot']['columns'])
        ratio=[model[i]/scene[i] for i in range(2)]
        delta=max(abs(ratio[i]-row['comparison']['focalRatio'+axis]) for i,axis in enumerate('XY'))
        center_distance=math.dist(origin_a,origin_b)
        assert delta<1e-5,(name,row['draw'],delta)
        assert center_distance<=1e-3,(name,row['draw'],center_distance)
        rows.append({'draw':row['draw'],'role':row['role'],'focalRatio':ratio,'cameraCenterDistance':center_distance,'ratioDeltaFromPreviousPython':delta,'liveTransformAllowed':False})
    results.append({'capture':name,'drawsChecked':len(rows),'maxRatioDelta':max(r['ratioDeltaFromPreviousPython'] for r in rows),'maxCameraCenterDistance':max(r['cameraCenterDistance'] for r in rows),'rows':rows})
    all_rows.extend(rows)
assert len(all_rows)==212,len(all_rows)
roles=json.loads((captures/'host-09'/'role-fingerprints.json').read_text(encoding='utf-8-sig'))['roles']
catalog={'scope':'Diagnostic reviewed capture fingerprints only. NOT a deployment allowlist. No automatic runtime loading.','entries':[{'vertexSha256':pair.split(':')[0],'fragmentSha256':pair.split(':')[1],'matrixName':'hlslcc_mtx4x4unity_MatrixVP','role':role,'transformAccepted':False} for pair,role in roles.items() if role in ('weapon','arms')]}
report={'scope':'Native math equivalence on existing matrices, not native event replay or game acceptance.','libraryPath':str(library_path),'librarySha256':hashlib.sha256(library_path.read_bytes()).hexdigest(),'drawsChecked':len(all_rows),'results':results,'runtimeIntegrated':False,'liveTransformAllowed':False,'coverageProofAvailableFromTheseJsonFiles':False,'gameplayPresentationProofAvailableFromTheseJsonFiles':False}
output.mkdir(parents=True,exist_ok=True)
(output/'native-camera-evidence.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
(output/'game-diagnostic-catalog.json').write_text(json.dumps(catalog,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'drawsChecked':len(all_rows),'captures':[{'capture':r['capture'],'drawsChecked':r['drawsChecked'],'maxRatioDelta':r['maxRatioDelta']} for r in results],'runtimeIntegrated':False}))
