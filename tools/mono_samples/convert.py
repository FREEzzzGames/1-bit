import os,sys,subprocess,re,json,hashlib,unicodedata,wave,struct,math,csv
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from collections import Counter
ROOT=Path('out/FREEzzzSampler');SAMPLES=ROOT/'Samples';ROOT.mkdir(parents=True,exist_ok=True)
packs=json.loads(Path('ready.json').read_text()); files=[]; seen_paths=set()
def ascii_name(s,limit=44):
 s=unicodedata.normalize('NFKD',s).encode('ascii','ignore').decode()
 s=re.sub(r'[^A-Za-z0-9+_.#-]+','_',s).strip('_.-')
 return (s or 'Sound')[:limit]
def noteval(s):
 try:return int(s)
 except:pass
 m=re.fullmatch(r'([A-Ga-g])([#b]?)(-?\d+)',s or '')
 if not m:return -1
 return (int(m[3])+1)*12+dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)[m[1].upper()]+(1 if m[2]=='#' else -1 if m[2]=='b' else 0)
def sfz_map(root):
 out={}
 for f in root.rglob('*.sfz'):
  txt=f.read_text(errors='replace');txt=re.sub(r'//[^\n]*','',txt);globalctx={};group={};control={}
  sections=re.split(r'<(global|group|region|control|master)>',txt,flags=re.I)
  for kind,body in zip(sections[1::2],sections[2::2]):
   fields={m.group(1).lower():m.group(2).strip() for m in re.finditer(r'([A-Za-z0-9_]+)\s*=\s*(.*?)(?=\s+[A-Za-z0-9_]+\s*=|$)',body,re.S)}
   kind=kind.lower()
   if kind=='global':globalctx=fields;group={}
   elif kind=='group':group=fields
   elif kind=='control':control=fields
   elif kind=='region':
    d={**globalctx,**group,**fields};s=d.get('sample')
    if not s:continue
    sf=(f.parent/control.get('default_path','').replace('\\','/')/s.replace('\\','/')).resolve()
    k=str(sf).lower()
    if k not in out:out[k]=d
 return out
def rate_of(p):
 try:
  with p.open('rb') as f:
   h=f.read(4)
   if h==b'RIFF':
    f.read(8)
    while True:
     c=f.read(8)
     if len(c)<8:break
     name,n=struct.unpack('<4sI',c)
     if name==b'fmt ':return struct.unpack('<HHI',f.read(8))[2]
     f.seek(n+(n%2),1)
   if h==b'fLaC':
    a=f.read(4);stream=f.read(34);return int.from_bytes(stream[10:18],'big')>>44
 except:pass
 return 44100
trmap={'bd8':'Kick','sd8':'Snare','ch8':'Hat_Closed','oh8':'Hat_Open','cy8':'Cymbal','ht8':'Tom_High','mt8':'Tom_Mid','lt8':'Tom_Low','hc8':'Conga_High','mc8':'Conga_Mid','lc8':'Conga_Low','rs8':'Rim','cl8':'Claves','cp8':'Clap','ma8':'Maraca','cb8':'Cowbell'}
for p in sorted(packs,key=lambda x:x['id']):
 r=Path('sources/extracted')/p['id']; sm=sfz_map(r)
 for f in sorted(r.rglob('*')):
  if not f.is_file() or f.suffix.lower() not in ['.wav','.wave','.flac','.aif','.aiff'] or f.stat().st_size<100 or f.name.startswith('._'):continue
  if re.search(r'(^|[-_ /])demo([-. _/]|$)',str(f),re.I):continue
  cat=p['category'];pack=p['id'];parts=f.relative_to(r).parts;sub=''; raw=f.stem
  if pack=='TR808_Fischer':sub=trmap.get(f.parent.name.lower(),'Other');raw=sub+'_'+raw
  elif pack=='Phazite':
   folder=parts[1] if len(parts)>2 else ''
   cat={'808s':'BASS','Drums':'DRUMS','Loops':'LOOPS','FX':'FX','Foley':'FOLEY'}.get(folder,'FX')
   sub=parts[2] if folder=='Drums' and len(parts)>3 else ''
  elif pack in ['BigRusty','Unruly','SwirlyBrushes','Frankensnare','VirtuosityPerc']:
   sub=f.parent.name if f.parent!=r else ''
   raw=raw.split(' - ',1)[-1]
  else:
   if f.parent.name.lower() not in ['samples','sample','wav','flac'] and len(parts)>=3:
    sub=f.parent.name
   if 'sample' in sub.lower():sub=''
  sub=ascii_name(sub,24) if sub else ''
  name=ascii_name(raw,40)
  rel=Path('Samples')/cat/ascii_name(pack,30)
  if sub:rel/=sub
  dest=rel/(name+'.wav');i=2
  while str(dest).lower() in seen_paths:
   dest=rel/(name[:35]+f'_{i}.wav');i+=1
  seen_paths.add(str(dest).lower())
  d=sm.get(str(f.resolve()).lower(),{});rootnote=noteval(d.get('pitch_keycenter',d.get('key','')))
  if not 0<=rootnote<=127:rootnote=-1
  if cat in ['DRUMS','PERC','FOLEY','LOOPS']:rootnote=-1
  if pack=='Phazite' and cat=='BASS' and rootnote<0:
   # file names explicitly contain pitch class; octave not given, leave unknown.
   rootnote=-1
  def ival(k,default=-1):
   try:return int(float(d.get(k,default)))
   except:return default
  files.append((p,f,dest,rootnote,ival('lokey'),ival('hikey'),ival('lovel'),ival('hivel'),ival('loop_start'),ival('loop_end'),raw))
print('FILES',len(files),flush=True)
def convert(task):
 p,f,dest,n,lo,hi,lov,hiv,ls,le,raw=task
 q=ROOT/dest;q.parent.mkdir(parents=True,exist_ok=True)
 # deterministic mono fold-down, resample, 16-bit dither; keep lengths and original relative levels.
 args=['ffmpeg','-nostdin','-v','error','-threads','1','-i',str(f),'-map','0:a:0','-vn','-sn','-dn','-af','aresample=44100:osf=s16:dither_method=triangular:rematrix_maxval=1','-ac','1','-ar','44100','-c:a','pcm_s16le','-f','s16le','pipe:1']
 try:
  data=subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=80).stdout
  if not data or len(data)%2:raise ValueError('bad PCM')
  a=np.frombuffer(data,dtype='<i2');frames=len(a)
  if np.max(np.abs(a.astype(np.int32)))<8:raise ValueError('silent')
  with wave.open(str(q),'wb') as w:w.setparams((1,2,44100,frames,'NONE','not compressed'));w.writeframes(data)
  peak=np.max(np.abs(a.astype(np.int32)));sr=rate_of(f)
  if ls>=0 and le>ls and sr>0:
   ls=round(ls*44100/sr);le=round((le+1)*44100/sr)
   if not 0<=ls<le<=frames:ls=le=-1
  else:ls=le=-1
  # precomputed 120 min/max waveform pairs signed int8, for native preview. Exact sample bounds still editable.
  idx=np.linspace(0,frames,121,dtype=int); peaks=[]
  for j in range(120):
   sl=a[idx[j]:idx[j+1]]
   if len(sl)==0:peaks+=[0,0]
   else:peaks+=[int(np.clip(np.floor(sl.min()/256),-128,127)),int(np.clip(np.ceil(sl.max()/256),-128,127))]
  return {'path':dest.as_posix(),'category':dest.parts[1],'pack':dest.parts[2],'name':q.stem,'frames':frames,'bytes':q.stat().st_size,'root_midi':n,'lo_key':lo,'hi_key':hi,'lo_vel':lov,'hi_vel':hiv,'loop_start':ls,'loop_end_exclusive':le,'peak_q15':int(peak),'source_id':p['id'],'source_path':str(f.relative_to(Path('sources/extracted')/p['id'])),'sha256':hashlib.sha256(q.read_bytes()).hexdigest(),'peaks':bytes((x%256 for x in peaks))},None
 except Exception as e:
  q.unlink(missing_ok=True);return None,(str(f),str(e)[:250])
rows=[];errs=[]
with ThreadPoolExecutor(max_workers=8) as ex:
 for i,(r,e) in enumerate(ex.map(convert,files),1):
  if r:rows.append(r)
  if e:errs.append(e)
  if i%100==0:print('CONVERT',i,'OK',len(rows),'ERR',len(errs),flush=True)
# deterministic order and exact duplicate data removal, keep provenance of duplicates in manifest.
rows.sort(key=lambda r:r['path'].lower());unique=[];dupes=[];hashes={}
for r in rows:
 if r['sha256'] in hashes:
  (ROOT/r['path']).unlink();dupes.append({'source':r['source_id'],'path':r['source_path'],'same_as':hashes[r['sha256']]});continue
 hashes[r['sha256']]=r['path'];unique.append(r)
rows=unique
cols=['id','category','pack','name','path','frames','bytes','root_midi','lo_key','hi_key','lo_vel','hi_vel','loop_start','loop_end_exclusive','peak_q15','peak_offset','source_id']
with (ROOT/'Peaks.bin').open('wb') as peakfile:
 for i,r in enumerate(rows):
  r['id']=i+1;r['peak_offset']=i*240;peakfile.write(r.pop('peaks'))
with (ROOT/'Library.tsv').open('w',encoding='ascii',newline='') as f:
 w=csv.DictWriter(f,fieldnames=cols,delimiter='\t',extrasaction='ignore',lineterminator='\n');w.writeheader();w.writerows(rows)
(ROOT/'Sources.json').write_text(json.dumps({'format':'MONO samples 1','licenses':'CC0-1.0','packs':[{k:v for k,v in p.items() if k!='archive'} for p in packs],'files':rows,'duplicates':dupes,'conversion_errors':errs},ensure_ascii=False,indent=2))
Path('converted.json').write_text(json.dumps({'count':len(rows),'size':sum(r['bytes'] for r in rows),'categories':dict(Counter(r['category'] for r in rows)),'errors':errs,'duplicates':len(dupes)},indent=2))
print('DONE',Path('converted.json').read_text(),flush=True)
