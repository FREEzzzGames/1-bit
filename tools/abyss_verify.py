from pathlib import Path
import base64, hashlib, struct, sys, re
root=Path(__file__).resolve().parents[1]
src=root/'firmware/Abyss'
s=(src/'Abyss.ino').read_text()
assert s.count('setRotation(')==1 and 'M5Cardputer.Display.setRotation(0);' in s
assert 'cv.createSprite' not in s and 'DISPLAY ERROR' not in s and 'cv.present(M5Cardputer.Display,displayFlip,bright)' in s
assert 'WiFi.begin' not in s and 'fz-abyss' in s and 'setSwapBytes(true)' in s
assert '0x073a,0x27ec,0xfe47' in s and 'case TIMELINE:' in s and 'case LOCKED:' in s
assert 'sv.lang^=1' in s and 'crewDE' in s and 'storyDE' in s
for files,prefix,count,bytesize in [(['Art.h'],'art',16,17*240),(['DetailArt0.h','DetailArt1.h'],'detail',48,17*112),(['ProfileArt.h'],'profile',9,10*92)]:
 a='\n'.join((src/f).read_text() for f in files)
 frames=re.findall(prefix+r'(\d+)\[\] PROGMEM =\s*(.*?)\s*;',a,re.S)
 assert len(frames)==count,(prefix,len(frames));assert sorted(int(i) for i,_ in frames)==list(range(count))
 for n,body in frames:
  raw=base64.b64decode(''.join(re.findall(r'"([^"]+)"',body)),validate=True)
  assert len(raw)==bytesize,(prefix,n,len(raw));assert len(set(raw))>1
assert len(re.findall(r'\{[0-9,]+\}',(src/'Font.h').read_text()))==131
story=(src/'Story.h').read_text()
assert len(re.findall(r'\{\d+,\d+,"[^"]+","[^"]+"\}',story))==96
assert len(re.findall(r'"ФИГУРА [A-I]"',story))==9 and len(re.findall(r'"PERSON [A-I]"',story))==9
assert 'static const Scene storyRU[16]' in story and 'static const Scene storyDE[16]' in story
print('16 native 1-bit photos, 48 close-ups, 9 dossiers, 3 exact RGB565 palettes, RU/DE, rotation 0: verified')
if len(sys.argv)>1:
 image=Path(sys.argv[1]);raw=image.read_bytes()
 assert 300_000<len(raw)<=0x330000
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
 for token in [b'fz-abyss',b'ABYSS R1.0',b'NEREUS-9 / 1989',b'ELIAS NORD',b'EREIGNISFOLGE']:
  assert token in raw,token
 print(f'{image.name}: ESP32-S3 app, {len(raw)} bytes, checksum and digest OK')
 print(hashlib.sha256(raw).hexdigest(),image.name)
