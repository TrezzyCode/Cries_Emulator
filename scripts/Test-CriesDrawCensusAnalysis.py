"""Owned census-analysis fixtures, without renderer/process access."""
import importlib.util,json
from pathlib import Path
import tempfile
spec=importlib.util.spec_from_file_location('census_analysis',Path(__file__).with_name('Analyze-CriesDrawCensus.py'))
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
passed=0
def check(value):
 global passed
 assert value
 passed+=1
def reject(action):
 try:action()
 except ValueError:check(True);return
 raise AssertionError('Incomplete or invalid census accepted')
with tempfile.TemporaryDirectory(prefix='cries-census-analysis-') as name:
 path=Path(name)/'events.jsonl'
 row=dict(vertex='a'*64,fragment='b'*64,role=0,mode=4,indexed=False,draws=2,submitted=6,nonpositive=0)
 data=dict(schema=1,status=2,started=100,ended=12600,total=3,unattributed=1,overflow=0,saturated=0,entries=[row])
 def write(d):path.write_text(json.dumps(dict(kind=11,census=d))+'\n',encoding='utf-8')
 write(data);report=module.analyze(path);check(report['totalObserved']==3 and len(report['families'])==1 and report['filteringEnabled'] is False)
 data['entries'].append(dict(row,indexed=True));data['total']=5;write(data);check(len(module.analyze(path)['families'])==2)
 data['status']=1;write(data);reject(lambda:module.analyze(path))
 data['status']=2;data['saturated']=1;write(data);reject(lambda:module.analyze(path))
 data['saturated']=0;data['total']=6;write(data);reject(lambda:module.analyze(path))
 data['total']=5;data['entries'][0]['fragment']='not a digest';write(data);reject(lambda:module.analyze(path))
print(json.dumps(dict(passed=passed,scope='Owned completed-session selection, primitive separation, conservative output and malformed counter/source rejection')))
