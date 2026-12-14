#!/bin/bash
# ana.sh DIR : for each N.rd.gz in DIR: chip fix, cffdump decode, dump shaders, dedupe, disassemble -> DIR/N/
set -u
D=$1; CFF=${CFFDUMP:-cffdump}; DIS=${DIS:-$(dirname "$0")/dis}
for g in "$D"/*.rd.gz; do
  n=$(basename "$g" .rd.gz); o="$D/$n"; [ -f "$o/done" ] && continue
  mkdir -p "$o/raw"; python3 -I "$(dirname "$0")/rdfix.py" "$g" "$o/x.rd" >/dev/null
  timeout 300 $CFF --no-color --no-pager "$o/x.rd" > "$o/dec.txt" 2>&1
  (cd "$o/raw" && timeout 300 $CFF --no-color --no-pager --dump-shaders ../x.rd >/dev/null 2>&1)
  rm -f "$o/x.rd"
  : > "$o/shaders.txt"
  for s in $(cd "$o/raw" && ls *.co3 2>/dev/null); do sha1sum "$o/raw/$s"; done | sort -k1,1 -u | while read h f; do
    echo "=== $(basename $f) ${h:0:12}" >> "$o/shaders.txt"; $DIS "$f" 840 | sed '/^end$/q' >> "$o/shaders.txt"
  done
  rm -rf "$o/raw"; touch "$o/done"
done
