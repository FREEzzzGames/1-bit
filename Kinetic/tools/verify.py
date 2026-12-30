"""Check an ESP32-S3 application image and the exact rotation used by KINETIC."""
import hashlib
from pathlib import Path
import struct
import sys

source=Path("Cardputer/Cardputer.ino").read_text()
assert source.count("setRotation(")==1 and "lcd.setRotation(0)" in source
assert "kinetic_frame(code,tiltX,tiltY,twist)" in source
assert all(x not in source for x in ("WiFi", "BLEDevice", "HTTPClient", "SD.begin"))
image = Path(sys.argv[1])
raw = image.read_bytes()
assert 600_000 < len(raw) <= 0x330000
assert raw[0] == 0xe9 and 1 <= raw[1] <= 16
assert struct.unpack_from("<H", raw, 12)[0] == 9
assert raw[23] == 1
assert raw[32:36] == bytes.fromhex("3254cdab")
pos, checksum = 24, 0xef
for _ in range(raw[1]):
    addr, size = struct.unpack_from("<II", raw, pos)
    pos += 8
    assert size % 4 == 0 and pos + size <= len(raw)
    for value in raw[pos:pos + size]:
        checksum ^= value
    pos += size
end = (pos+16) & ~15
assert raw[end-1] == checksum and len(raw) == end+32
assert hashlib.sha256(raw[:end]).digest() == raw[end:]
print(f"{image.name}: ESP32-S3 app, {len(raw)} bytes, {raw[1]} segments, checksum and digest OK")
print(hashlib.sha256(raw).hexdigest(), image.name)

for mark in (b"FLUX", b"1234QWERASDFZXCV", b"ROTOR", b"SPACE PULL"):
    assert mark in raw
