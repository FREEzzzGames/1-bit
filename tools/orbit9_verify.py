"""Validate the M5Launcher application image built by Arduino for Cardputer ADV."""
from pathlib import Path
import hashlib
import struct
import sys

image = Path(sys.argv[1])
raw = image.read_bytes()
assert 100_000 < len(raw) <= 0x330000
assert raw[0] == 0xE9 and 0 < raw[1] <= 16
assert struct.unpack_from('<H', raw, 12)[0] == 9, 'ESP32-S3 required'
assert raw[23] == 1, 'appended hash required'
assert raw[32:36] == bytes.fromhex('3254cdab'), 'no ESP app descriptor'
assert raw[0x8000:0x8003] != bytes.fromhex('aa5001'), 'unexpected merged image'
pos = 24
checksum = 0xef
for _ in range(raw[1]):
    addr, size = struct.unpack_from('<II', raw, pos)
    pos += 8
    assert size % 4 == 0 and pos + size <= len(raw)
    for value in raw[pos:pos + size]:
        checksum ^= value
    pos += size
end = (pos + 16) & ~15
assert raw[end - 1] == checksum, 'segment checksum mismatch'
assert len(raw) == end + 32, 'size mismatch'
assert hashlib.sha256(raw[:end]).digest() == raw[end:], 'image digest mismatch'
for token in [b'fzorbit9', b'ORBIT9'] + [s.encode() for s in (
        'БИЛЬЯРД', 'ДИНО', 'МОЛНИЯ', 'СТЕКЛО', 'ЛАБИРИНТ', 'СТРУНЫ', 'ПРУЖИНА', 'СПИННЕР', 'МАЯТНИК')]:
    assert token in raw, token
print(f'{image.name} ESP32-S3 app, {len(raw)} bytes, {raw[1]} segments, checksum and digest OK')
print(hashlib.sha256(raw).hexdigest(), image.name)
