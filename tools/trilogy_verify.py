from pathlib import Path
import base64,hashlib,struct,sys,re
root=Path(__file__).resolve().parents[1]
src=root/'firmware/Trilogy'
s=(src/'TrilogyApp.h').read_text()
assert s.count('setRotation(')==1 and 'M5Cardputer.Display.setRotation(0);' in s
assert 'setSwapBytes(true)' in s and 'fz-trilogy' in s and 'InterfaceSettings' in s
assert '0xffff,0x073a,0x27ec,0xfe47' in s and 'syncAll' in s
hashes={}
for name,ns,n,m in [('Polar','fz-lastsignal',10,8),('Abyss','fz-abyss',16,9),('Metro','fz-metro',16,9)]:
 p=src/'src'/name
 episode=(p/'Episode.h').read_text()
 assert ns in episode and 'setRotation(' not in episode and 'cv.present(M5Cardputer.Display,displayFlip,bright)' in episode
 assert 'crewDE' in episode and 'storyDE' in episode and 'syncTheme()' in episode
 h=set()
 for files,prefix,count,bytesize in [(['Art.h'],'art',n,17*240),(['DetailArt.h'] if name=='Polar' else ['DetailArt0.h','DetailArt1.h'],'detail',n*3,17*112),(['ProfileArt.h'],'profile',m,10*92)]:
  a='\n'.join((p/f).read_text() for f in files)
  frames=re.findall(prefix+r'(\d+)\[\] PROGMEM =\s*(.*?)\s*;',a,re.S)
  assert len(frames)==count,(name,prefix,len(frames));assert sorted(int(i) for i,_ in frames)==list(range(count))
  for i,body in frames:
   raw=base64.b64decode(''.join(re.findall(r'"([^"]+)"',body)),validate=True)
   assert len(raw)==bytesize,(name,prefix,i,len(raw));assert len(set(raw))>1
   if prefix=='art':h.add(hashlib.sha256(raw).digest())
 assert len(h)==n and all(h.isdisjoint(x) for x in hashes.values()),name
 hashes[name]=h
 story=(p/'Story.h').read_text()
 assert len(re.findall(r'\{\d+,\d+,"[^"]+","[^"]+"\}',story))==n*6
print('42 distinct native bitonal photos, 126 close-ups, 26 dossiers, RU/DE, 4 palettes, rotation 0: verified')
if len(sys.argv)>1:
 image=Path(sys.argv[1]);raw=image.read_bytes()
 assert 700_000<len(raw)<=0x330000
 assert raw[0]==0xe9 and 0<raw[1]<=16
 assert struct.unpack_from('<H',raw,12)[0]==9 and raw[23]==1
 assert raw[32:36]==bytes.fromhex('3254cdab')
 pos=24;checksum=0xef
 for _ in range(raw[1]):
  addr,size=struct.unpack_from('<II',raw,pos);pos+=8
  assert size%4==0 and pos+size<=len(raw)
  for value in raw[pos:pos+size]:checksum^=value
  pos+=size
 end=(pos+16)&~15
 assert raw[end-1]==checksum and len(raw)==end+32
 assert hashlib.sha256(raw[:end]).digest()==raw[end:]
 for token in [b'fz-trilogy',b'fz-lastsignal',b'fz-abyss',b'fz-metro',b'ABYSS R1.0',b'METRO R1.0',b'LAST SIGNAL R1.1',b'PAWEL KRYLOW']:
  assert token in raw,token
 print(f'{image.name}: ESP32-S3 app, {len(raw)} bytes, checksum and digest OK')
 print(hashlib.sha256(raw).hexdigest(),image.name)
