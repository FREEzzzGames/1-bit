import json, hashlib, os, shutil, urllib.request, concurrent.futures, subprocess, sys
from pathlib import Path
from extract import extract
import py7zr
from pathlib import PurePosixPath
packs=json.loads(Path('sources.lock.json').read_text())
Path('cache').mkdir(exist_ok=True)
def load(p):
 dest=Path(p['archive']); h=hashlib.sha256()
 req=urllib.request.Request(p['url'],headers={'User-Agent':'FREEzzz-MONO-CC0-library/1.0'})
 with urllib.request.urlopen(req,timeout=120) as f,open(str(dest)+'.part','wb') as o:
  for b in iter(lambda:f.read(1024*1024),b''):
   h.update(b);o.write(b)
 assert h.hexdigest()==p['sha256'], (p['id'],'SHA256 mismatch')
 assert Path(str(dest)+'.part').stat().st_size==p['size']
 os.replace(str(dest)+'.part',dest)
 print('DOWNLOADED',p['id'],p['size'],flush=True)
 if dest.suffix=='.7z':
  root=Path('sources/extracted')/p['id'];root.mkdir(parents=True,exist_ok=True)
  try:
   with py7zr.SevenZipFile(dest,'r') as z:
    names=[n for n in z.getnames() if not PurePosixPath(n).is_absolute() and '..' not in PurePosixPath(n).parts and PurePosixPath(n).suffix.lower() in ['.wav','.wave','.flac','.aif','.aiff','.sfz','.txt','.md','.json']]
    z.extract(path=root,targets=names)
   return
  except Exception:
   shutil.rmtree(root,ignore_errors=True)
 extract(p)
with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex: list(ex.map(load,packs))
Path('ready.json').write_text(json.dumps(packs))
subprocess.run([sys.executable,'convert.py'],check=True)
subprocess.run([sys.executable,'finish.py'],check=True)
