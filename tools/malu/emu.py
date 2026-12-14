#!/usr/bin/env python3
"""emu.py SHADERS_TXT [shader_index] : run the address math of a blob coop-matrix shader for lanes 0..63 of
subgroup 0 (workgroup 0) and print which dword offsets each load/store touches per lane, plus MALU instrs.
Inputs: r0.x=local x, r0.y=local y, r48.x = local size x (from NDRANGE), wg ids = 0, lane id op (c026) = lane."""
import re, sys
txt = open(sys.argv[1]).read()
parts = re.split(r'^=== .*$', txt, flags=re.M)[1:]
heads = re.findall(r'^=== (.*)$', txt, flags=re.M)
idx = int(sys.argv[2]) if len(sys.argv) > 2 else 0
lines = parts[idx].strip().split('\n')
LX = int(sys.argv[3]) if len(sys.argv) > 3 else 128
M32 = 0xffffffff
def parse_reg(t):
    t = t.strip()
    neg = '(neg)' in t
    t = re.sub(r'\((last|r|neg|abs)\)', '', t).strip()
    m = re.match(r'^(h?)r(\d+)\.([xyzw])(?:\+(\d+))?$', t)
    if m:
        n = int(m.group(2)) * 4 + 'xyzw'.index(m.group(3))
        return ('r', n, bool(m.group(1)), int(m.group(4) or 0), neg)
    m = re.match(r'^(-?\d+)$', t)
    if m:
        v = int(m.group(1)); return ('i', v, False, 0, neg)
    m = re.match(r'^p0\.x$', t)
    if m: return ('p', 0, False, 0, neg)
    return ('?', t, False, 0, neg)
regs = {}
def get(op, lane):
    k, n, h, add, neg = op
    if k == 'i':
        v = n & M32
        return ((-v) & M32) if neg else v
    if k == 'r':
        v = regs.get(n, [None]*64)[lane]
        if v is None: return None
        return v
    return None
def setr(n, lane, v):
    regs.setdefault(n, [None]*64)[lane] = None if v is None else v & M32
def rn(n): return 'r%d.%s' % (n // 4, 'xyzw'[n % 4])
# initial state
for l in range(64):
    setr(0, l, l % LX); setr(1, l, l // LX); setr(48*4, l, LX)
    for c in (51*4+3, 52*4+0, 52*4+1, 52*4+2): setr(c, l, 0)
ops2 = {
 'add.s': lambda a, b: a + b, 'add.u': lambda a, b: a + b, 'sub.s': lambda a, b: a - b, 'sub.u': lambda a, b: a - b,
 'shl.b': lambda a, b: a << (b & 31), 'shr.b': lambda a, b: a >> (b & 31),
 'ashr.b': lambda a, b: (a - (1 << 32) if a & 0x80000000 else a) >> (b & 31),
 'or.b': lambda a, b: a | b, 'and.b': lambda a, b: a & b, 'xor.b': lambda a, b: a ^ b,
 'mul.u24': lambda a, b: (a & 0xffffff) * (b & 0xffffff), 'mull.u': lambda a, b: a * b,
 'max.u': max, 'min.u': min, 'max.s': max, 'min.s': min,
}
ops3 = {
 'mad.u24': lambda a, b, c: (a & 0xffffff) * (b & 0xffffff) + c, 'mad.s24': lambda a, b, c: a * b + c,
 'shrm': lambda s1, s2, s3: (s2 >> (s1 & 31)) & s3, 'shlm': lambda s1, s2, s3: (s2 << (s1 & 31)) & s3,
 'shrg': lambda s1, s2, s3: (s2 >> (s1 & 31)) | s3, 'shlg': lambda s1, s2, s3: (s2 << (s1 & 31)) | s3,
 'andg': lambda s1, s2, s3: (s2 & s1) | s3,
}
out = []
for raw in lines:
    s = raw.split(';')[0].strip()
    s2 = re.sub(r'^(\((sy|ss|jp|eolm|ul|nop\d|rpt\d|sat)\))+', '', s).strip()
    if not s2 or s2.startswith('l') and s2.endswith(':'): continue
    if s2.startswith('no match'):
        hx = s2.split(':')[1].strip(); v = int(hx, 16)
        if (v >> 61) == 6 and ((v >> 14) & 0x3f) == 0b100110:
            dreg = (v >> 32) & 0xff
            for l in range(64): setr(dreg, l, l)
            out.append('  laneid -> ' + rn(dreg)); continue
        out.append('  MALU/unknown ' + hx); continue
    m = re.match(r'^(\S+)\s*(.*)$', s2)
    name, args = m.group(1), m.group(2)
    a = [x.strip() for x in re.split(r',(?![^\[]*\])', args)] if args else []
    base = name
    if base in ('nop', 'end', 'br', 'cmps.u.gt', 'cmps.s.lt', 'cmps.u.lt', 'cmps.u.ge', 'jump', 'getone', 'bar', 'fence') or base.startswith('cmps') or base.startswith('br'):
        if base == 'end': break
        continue
    if base.startswith('mov') or base.startswith('cov'):
        d = parse_reg(a[0]); sr = parse_reg(a[1])
        for l in range(64): setr(d[1], l, get(sr, l))
        continue
    if base in ops2 and len(a) == 3:
        d, x, y = map(parse_reg, a)
        for l in range(64):
            vx, vy = get(x, l), get(y, l)
            setr(d[1], l, None if vx is None or vy is None else ops2[base](vx, vy))
        continue
    if base in ops3 and len(a) == 4:
        d, x, y, z = map(parse_reg, a)
        for l in range(64):
            v = [get(t, l) for t in (x, y, z)]
            setr(d[1], l, None if None in v else ops3[base](*v))
        continue
    if base.startswith('ldib') or base.startswith('isam') or base.startswith('stib') or base.startswith('ldg') or base.startswith('stg') or base.startswith('ldl') or base.startswith('stl'):
        if base.startswith('isam'):
            d = parse_reg(a[0].split(')')[-1]); off = parse_reg(a[1]); res = a[3]
        elif base.startswith('ldib'):
            d = parse_reg(a[0]); off = parse_reg(a[1]); res = 'ibo:' + a[2]
        elif base.startswith('stib'):
            d = parse_reg(a[0]); off = parse_reg(a[1]); res = 'ibo:' + a[2]
        else:
            d = parse_reg(a[0]); off = parse_reg(a[1]); res = '?'
        vals = [get(off, l) for l in range(64)]
        vals = [None if v is None else v + off[3] for v in vals]
        cnt = re.search(r'\.(\d)\.', base); cnt = int(cnt.group(1)) if cnt else 4
        out.append('  %-60s dst %s res %s dword offs lane0..7 %s ... lane63 %s' % (base, rn(d[1]), res, vals[:8], vals[63]))
        # loads overwrite dst: mark unknown
        if not base.startswith('st'):
            n = 4 if base.startswith('isam') else cnt
            for i in range(n):
                for l in range(64): setr(d[1] + i, l, None)
        continue
    if re.match(r'^c026', s2): continue
    out.append('  (skip) ' + s2[:60])
# lane id instruction: handled by pre-pass below
print(heads[idx]); print('\n'.join(out))
