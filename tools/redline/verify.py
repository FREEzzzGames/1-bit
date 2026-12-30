from pathlib import Path
import struct, hashlib, sys, re
source=Path('firmware/Redline/Redline.ino').read_text()
assert re.findall(r'setRotation\((.*?)\)',source)==['0']
assert 'setSwapBytes(true)' in source
assert not any(term in source for term in ('WiFi','HTTPClient','configTime','Bluetooth'))
if sys.argv[1:2]==["--tune"]:
 def values(path):return [float(v) for v in re.findall(r"^([0-9.]+)f,",Path(path).read_text(),re.M)]
 a,b=values(sys.argv[2]),values("firmware/Redline/Tune.h")
 assert len(a)==len(b)==72 and max(abs(x-y) for x,y in zip(a,b))<0.005
 sys.exit(0)
if len(sys.argv)>1:
 image=Path(sys.argv[1]);raw=image.read_bytes()
 assert 520_000<len(raw)<=0x330000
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
 for token in [b"fz-redline",b"911 GT3",b"CHIRON","ИЗБРАННОЕ".encode(),"НЕЙТРАЛЬ".encode()]:
  assert token in raw,token
 print(f'{image.name}: ESP32-S3 app, {len(raw)} bytes, checksum and digest OK')
 print(hashlib.sha256(raw).hexdigest(),image.name)

