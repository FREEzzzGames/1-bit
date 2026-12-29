from pathlib import Path
import hashlib,struct,sys
r=Path(__file__).resolve().parents[2]
src=r/'firmware/FreezzzMaps/Application.h'
s=src.read_text()
assert s.count('setRotation(')==1 and 'Display.setRotation(0)' in s
assert 'SPI.begin(40,39,14,12)' in s and 'Display.setSwapBytes(true)' in s
assert 'WiFi' not in s and 'validatePack' in s and 'fz-bw-maps' in s and 'Solver<SDIO' in s
if len(sys.argv)>1:
 p=Path(sys.argv[1]);raw=p.read_bytes()
 assert 250_000<len(raw)<=0x330000 and raw[0]==0xe9 and 0<raw[1]<=16
 assert struct.unpack_from('<H',raw,12)[0]==9 and raw[23]==1 and raw[32:36]==bytes.fromhex('3254cdab')
 pos=24;checksum=0xef
 for _ in range(raw[1]):
  addr,size=struct.unpack_from('<II',raw,pos);pos+=8
  assert size%4==0 and pos+size<=len(raw)
  for v in raw[pos:pos+size]:checksum^=v
  pos+=size
 end=(pos+16)&~15
 assert raw[end-1]==checksum and len(raw)==end+32 and hashlib.sha256(raw[:end]).digest()==raw[end:]
 for token in [b'/FREEzzzMaps',b'ch_nodes.bin',b'places.bin',b'fz-bw-maps',b'MAP DATA ERROR']:
  assert token in raw,token
 print(f'{p.name}: {len(raw)} bytes, ESP32-S3 image verified, SHA256 {hashlib.sha256(raw).hexdigest()}')
