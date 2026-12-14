#!/usr/bin/env python3
"""Copy an .rd (optionally .gz) replacing the CHIP_ID section so Mesa's cffdump (no A850 entry yet)
decodes A850 captures with the A840 table. Usage: rdfix.py IN OUT [chip_hex]"""
import sys, struct, gzip
src, dst = sys.argv[1], sys.argv[2]
chip = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x44050A31
raw = open(src, 'rb').read()
if raw[:2] == b'\x1f\x8b':
    raw = gzip.decompress(raw)
out = bytearray(); o = 0; n = 0
while o + 8 <= len(raw):
    t, l = struct.unpack_from('<II', raw, o)
    if t == 0xffffffff and l == 0xffffffff:   # section sync marker (libwrap/dlrec)
        out += raw[o:o+8]; o += 8; continue
    body = raw[o+8:o+8+l]
    if t == 14 and l == 8:   # RD_CHIP_ID
        body = struct.pack('<Q', chip); n += 1
    out += struct.pack('<II', t, len(body)) + body
    o += 8 + l
open(dst, 'wb').write(out)
print(f"{dst}: {len(out)} bytes, chip_id sections replaced: {n}")
