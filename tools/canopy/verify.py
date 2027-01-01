"""Check the exact application bytes distributed for M5Launcher."""
import hashlib
from pathlib import Path
import struct
import sys

image=Path(sys.argv[1])
raw=image.read_bytes()
assert 900_000 < len(raw) <= 0x330000
assert raw[0] == 0xe9 and 1 <= raw[1] <= 16
assert struct.unpack_from("<H",raw,12)[0] == 9
assert raw[23] == 1 and raw[32:36] == bytes.fromhex("3254cdab")
pos, checksum=24,0xef
for _ in range(raw[1]):
    addr, size=struct.unpack_from("<II",raw,pos)
    pos+=8
    assert size%4==0 and pos+size<=len(raw)
    for value in raw[pos:pos+size]:
        checksum^=value
    pos+=size
end=(pos+16)&~15
assert raw[end-1]==checksum and len(raw)==end+32
assert hashlib.sha256(raw[:end]).digest()==raw[end:]
for word in ("CANOPY","СБОРЩИКИ","РИВЬЕРА","РЕЗЕРВ","ТУРБО","СЕЗОН","fz-canopy","/FZCanopy/farm0.sav","/FZCanopy/farm1.sav"):
    assert word.encode() in raw, word
print(f"{image.name}: ESP32-S3 application, {len(raw)} bytes, {raw[1]} segments, checksum and digest OK")
print(hashlib.sha256(raw).hexdigest(),image.name)
