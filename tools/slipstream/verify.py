"""Check the downloadable image, not the merged flash file."""
from pathlib import Path
import struct
import hashlib
import sys

p = Path(sys.argv[1])
data = p.read_bytes()
assert 500_000 < len(data) <= 0x330000
assert data[0] == 0xe9 and 1 <= data[1] <= 16
assert struct.unpack_from("<H",data,12)[0] == 9
assert data[23] == 1 and data[32:36] == bytes.fromhex("3254cdab")
offset,checksum = 24,0xef
for _ in range(data[1]):
    addr,size = struct.unpack_from("<II",data,offset)
    offset += 8
    assert size%4 == 0 and offset+size <= len(data)
    for n in data[offset:offset+size]:
        checksum ^= n
    offset += size
end=(offset+16)&~15
assert data[end-1]==checksum
assert len(data)==end+32 and hashlib.sha256(data[:end]).digest()==data[end:]
for s in ("fz-slipstream","ВЫПОЛНЕНО","ПЕРВЫЕ ВОРОТА","ПРИЗЕМЛЕНИЕ","SLIPSTREAM","АЭРОСЪЁМКА","EXTRA NG","L-39C ALBATROS","БОЧКА"):
    assert s.encode() in data, s
print(p.name,"ESP32-S3 app",len(data),"bytes",data[1],"segments. Checksum and digest OK")
print("SHA256",hashlib.sha256(data).hexdigest())


