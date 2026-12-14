#!/usr/bin/env python3
# benchsum.py results.txt [baseline_cfg] : median value per scene x config, % vs baseline, flags held-clock misses
import sys, re, statistics, collections
rows = collections.defaultdict(list); miss = collections.Counter(); skin = []
base = sys.argv[2] if len(sys.argv) > 2 else 'exp:TU_A850_EXP=0'
order = []
for ln in open(sys.argv[1]):
    m = re.match(r'r(\d+) (\S+) (\S+) clk=(\d+)/?(\d*) tpl=(\d+) skin=(\d+) (.*)', ln)
    if not m: continue
    r, cfg, sc, clk, clk2, tpl, sk, rest = m.groups()
    if int(clk) != 1126000000 or (clk2 and int(clk2) != 1126000000): miss['clk:'+cfg] += 1
    if cfg not in order: order.append(cfg)
    skin.append(int(sk))
    v = re.search(r'value=([\d.]+)', rest)
    if int(tpl) > 5: miss[cfg] += 1
    if v: rows[(sc, cfg)].append(float(v.group(1)))
    else: rows[(sc, cfg)].append(None)
scenes = []
for (sc, cfg) in rows:
    if sc not in scenes: scenes.append(sc)
short = lambda c: c.replace('exp:', '').replace('TU_A850_EXP=', 'E').replace('IR3_SHADER_DEBUG=', '').replace('TU_DEBUG=', '')
print('scene'.ljust(10) + ''.join(short(c)[:13].rjust(14) for c in order))
for sc in scenes:
    b = [x for x in rows.get((sc, base), []) if x]
    bm = statistics.median(b) if b else None
    line = sc.ljust(10)
    for c in order:
        v = [x for x in rows.get((sc, c), []) if x]
        if not v: line += 'FAIL'.rjust(14); continue
        m = statistics.median(v)
        line += (('%.0f' % m) + ('' if not bm or c == base else ' %+.0f%%' % (100 * (m / bm - 1)))).rjust(14)
    print(line)
print('held-clock misses (thermal level > 5):', dict(miss), ' skin C min/max: %.1f/%.1f' % (min(skin) / 1000, max(skin) / 1000) if skin else '')
