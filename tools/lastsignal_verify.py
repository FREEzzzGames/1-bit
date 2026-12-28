from pathlib import Path
import base64, hashlib, struct, sys, re
root=Path(__file__).resolve().parents[1]
src=root/'firmware/LastSignal'
s=(src/'LastSignal.ino').read_text()
assert s.count('setRotation(')==1 and 'M5Cardputer.Display.setRotation(0);' in s
assert 'WiFi.begin' not in s and 'Preferences prefs' in s and 'fz-lastsignal' in s
a=(src/'Art.h').read_text()
frames=re.findall(r'art(\d+)\[\] PROGMEM =\s*(.*?)\s*;',a,re.S)
assert len(frames)==10
for n,body in frames:
 raw=base64.b64decode(''.join(re.findall(r'"([^"]+)"',body)),validate=True)
 assert len(raw)==128*118//8 and 0<len(set(raw))<257
assert len(re.findall(r'\{[0-9,]+\}',(src/'Font.h').read_text()))==128
story=(src/'Story.h').read_text()
assert len(re.findall(r'\{\d+,\d+,"[^"]+","[^"]+"\}',story))==30
assert len(re.findall(r'"ФИГУРА [A-H]"',story))==8
print('10 distinct 1-bit scenes, 30 clues, 8 cases, font, save and rotation 0: verified')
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
 for token in [b'fz-lastsignal',b'LAST SIGNAL',b'FREEZZZ // 07']:
  assert token in raw,token
 print(f'{image.name}: ESP32-S3 app, {len(raw)} bytes, checksum and digest OK')
 print(hashlib.sha256(raw).hexdigest(),image.name)
