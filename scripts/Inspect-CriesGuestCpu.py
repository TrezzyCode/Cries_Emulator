"""Read Android CPU topology and scheduler limits; never access game files/settings."""
import importlib.util,json
from pathlib import Path
root=Path(r'D:\Cries.prj')
spec=importlib.util.spec_from_file_location('cries_android',root/'scripts/Manage-CriesAndroidLite.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
a=module.Android(root,'Android_1')
queries={
 'online':('shell','cat','/sys/devices/system/cpu/online'),
 'present':('shell','cat','/sys/devices/system/cpu/present'),
 'possible':('shell','cat','/sys/devices/system/cpu/possible'),
 'guest_online_count':('shell','getconf','_NPROCESSORS_ONLN'),
 'guest_system_cpu_accounting':('shell','cat','/proc/stat'),
 'cpu_cgroup_quota':('shell','cat','/sys/fs/cgroup/cpu/cpu.cfs_quota_us'),
 'cpu_cgroup_period':('shell','cat','/sys/fs/cgroup/cpu/cpu.cfs_period_us'),
 'cpuset_topapp':('shell','cat','/dev/cpuset/top-app/cpus'),
 'cpuset_foreground':('shell','cat','/dev/cpuset/foreground/cpus'),
 'cpuset_background':('shell','cat','/dev/cpuset/background/cpus'),
 'bridge':('shell','getprop','ro.dalvik.vm.native.bridge')
}
result={'readOnly':True,'writes':[],'queries':{}}
for key,args in queries.items():
 try:
  value=a.run(*args).strip()
  if key=='guest_system_cpu_accounting':value='\n'.join(line for line in value.splitlines() if line.startswith('cpu'))
  result['queries'][key]={'value':value}
 except Exception as exc:result['queries'][key]={'unavailable':str(exc)[:250]}
out=Path(__file__).parent/'cpu-audit';out.mkdir(exist_ok=True)
(out/'guest-cpu.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(result,ensure_ascii=False,indent=2))
