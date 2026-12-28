from pathlib import Path
import hashlib,struct,sys,re
if sys.argv[1]=='--source':
    s=Path(sys.argv[2]).read_text()
    assert s.count("setRotation(")==1 and "M5Cardputer.Display.setRotation(0);" in s
    assert set(map(int,re.findall(r'case (\d+):',s)))==set(range(20))
    names=re.search(r'const char\* names\[\]=\{([^}]+)\}',s).group(1)
    assert len(re.findall(r'"[^"]+"',names))==20
    assert "CET-1CEST,M3.5.0,M10.5.0/3" in s
    print("20 distinct face branches, rotation 0, CET/CEST timezone verified")
    sys.exit(0)
image=Path(sys.argv[1]);raw=image.read_bytes()
assert 500_000<len(raw)<=0x330000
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
for token in [b'fzclock20',b'CLOCK COLLECTION',b'WORLD',b'WORD CLOCK',b'HOURGLASS',b'RADAR']:
    assert token in raw,token
print(f'{image.name} ESP32-S3 app, {len(raw)} bytes, {raw[1]} segments, checksum and digest OK')
print(hashlib.sha256(raw).hexdigest(),image.name)
