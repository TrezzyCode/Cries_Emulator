"""Validate public source paths and exact staged Git blobs before publishing."""
from pathlib import Path
import argparse, json, re, subprocess
ROOT = Path(__file__).resolve().parents[1]
ROOT_FILES = {'.gitignore', '.gitattributes', 'README.md', 'PRODUCT.md', 'project.json', 'tools.lock.json'}
DOCS = {'docs/DEVELOPMENT.md', 'docs/PUBLISHING.md', 'docs/RELEASE-NOTES.md', 'docs/REACT-UI.md', 'docs/RENDER-PERFORMANCE.md', 'docs/VIEWMODEL-LIVE-HAND.md', 'docs/CROSSHAIR.md'}
RULES = {
 'private key': rb'-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----',
 'GitHub credential': rb'(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{35,})',
 'AWS access key': rb'AKIA[0-9A-Z]{16}',
 'Google API credential': rb'AIza[0-9A-Za-z_-]{35}',
 'literal bearer credential': rb'Bearer\s+[A-Za-z0-9_-]{30,}\.[A-Za-z0-9_.-]{20,}',
}
def allowed(name):
 p=Path(name)
 if any(x.lower() in {'runtime','base','backups','inspect','.tools','.npm-cache','__pycache__','node_modules','dist','bin','obj'} or x.lower().startswith('profile-') for x in p.parts): return False
 if p.suffix.lower() in {'.exe','.dll','.pdb','.etl','.dmp','.pyc','.zip','.vdi','.vhd','.vhdx','.qcow2','.apk','.obb','.reg','.log','.pem','.key','.lock'}: return False
 if p.name.lower().startswith('.env'): return False
 return name in ROOT_FILES or name in DOCS or name.startswith(('src/','scripts/','assets/','catalog/','.github/','profiles/so2/','profiles/performance/','profiles/android/')) or name=='profiles/viewmodel/reviewed-source-variants.json'
def main():
 parser=argparse.ArgumentParser();parser.add_argument('--index',action='store_true');opt=parser.parse_args()
 names=subprocess.check_output(['git','ls-files','-z'],cwd=ROOT).decode('utf-8').split('\0')
 failures=[];count=size=0
 for name in filter(None,names):
  if not allowed(name): failures.append(name+': excluded path/type');continue
  if opt.index: data=subprocess.check_output(['git','show',':'+name],cwd=ROOT)
  else:
   p=ROOT/name
   if not p.exists() or p.is_symlink(): failures.append(name+': missing file or symlink');continue
   data=p.read_bytes()
  if len(data)>10*1024*1024: failures.append(name+': larger than source-file limit')
  if Path(name).suffix.lower() not in {'.png','.gif','.jpg','.jpeg','.ico','.webp'}:
   for label,pattern in RULES.items():
    if re.search(pattern,data): failures.append(name+': '+label)
  count+=1;size+=len(data)
 if failures: print('\n'.join(failures));return 1
 if not count: raise SystemExit('No tracked source files to publish')
 print(json.dumps(dict(files=count,bytes=size,stagedBlobs=opt.index,publishCheck='passed')));return 0
if __name__=='__main__': raise SystemExit(main())
