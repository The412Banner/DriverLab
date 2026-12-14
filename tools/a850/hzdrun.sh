#!/bin/bash
# hzdrun.sh TAG MHZ [ENV=VAL ...] : one HZD built-in benchmark in DroidDeck (Bionic), GPU held at MHZ, extra game env; result png in results/
S=127.0.0.1:5555; TAG=$1; MHZ=$2; shift 2; W=/root/work/hzd-rm; R=$W/results; mkdir -p $R; ID=2872182990
log(){ echo "$(date +%T) $*" | tee -a $R/$TAG.txt; }
shot(){ adb -s $S exec-out screencap -p > /tmp/hz.png; python3 -c "
from PIL import Image; im=Image.open('/tmp/hz.png').convert('RGB'); a=im.copy(); a.thumbnail((800,400)); a.save('$W/shots/w.jpg',quality=65)
c=im.crop((0,0,1300,1216)).convert('L'); h=c.histogram(); print(int(100*sum(h[:40])/sum(h)))" 2>/dev/null; }
pad(){ rootsh "echo $1 > /data/local/tmp/vpad.in"; sleep ${2:-0.8}; }
procs(){ rootsh "ps -A -o ARGS= | grep -c -i '[H]orizonZeroDawn.exe'"; }
: > $R/$TAG.txt; log "start $TAG mhz=$MHZ env=$*"
adb -s $S shell am force-stop com.tencent.ig; sleep 2
rootsh 'cat /data/data/com.tencent.ig/files/game-environment.json' > /tmp/ge.json
python3 - "$@" <<PY
import json,sys
d=json.load(open('/tmp/ge.json')); e={'DROIDDECK_NO_STEAM':'1','DROIDDECK_UPSCALE_MODE':'off'}
for kv in sys.argv[1:]:
    k,v=kv.split('=',1); e[k]=v
d['games']['$ID']=e; json.dump(d,open('/sdcard/Download/A850-test/dd-ge.json','w'),separators=(',',':'))
print(e)
PY
rootsh 'cat /sdcard/Download/A850-test/dd-ge.json > /data/data/com.tencent.ig/files/game-environment.json'
DRV=${DRV:-Banners-AIO_a850-malu-7da44f2}
rootsh 'cat /data/data/com.tencent.ig/shared_prefs/session.xml' > /tmp/ss.xml
python3 -c "import re,sys; t=open('/tmp/ss.xml').read(); t=re.sub(r'<string name=\"androidDriver\">[^<]*</string>','<string name=\"androidDriver\">'+sys.argv[1]+'</string>',t); t=re.sub(r'<string name=\"gpuDriverMode\">[^<]*</string>','<string name=\"gpuDriverMode\">manual</string>',t); t=re.sub(r'<string name=\"linuxDriver\">[^<]*</string>','<string name=\"linuxDriver\">Banners-AIO_a850-malu-7da44f2-Linux</string>',t); open('/sdcard/Download/A850-test/dd-ss.xml','w').write(t)" "$DRV"
rootsh 'cat /sdcard/Download/A850-test/dd-ss.xml > /data/data/com.tencent.ig/shared_prefs/session.xml'; log "driver $DRV: $(rootsh 'grep -E "androidDriver|linuxDriver|gpuDriverMode" /data/data/com.tencent.ig/shared_prefs/session.xml' | tr -s ' \n' ' ')"
GC=${GC:-off}; rootsh "cat /sdcard/Download/A850-test/gc-$GC.ini > '/data/data/com.tencent.ig/files/linuxfs/root/.local/share/Steam/steamapps/compatdata/$ID/pfx/drive_c/users/xuser/Documents/Horizon Zero Dawn/Saved Game/profile/graphicsconfig.ini'"; log "game config $GC: $(rootsh "grep UpscaleMethod '/data/data/com.tencent.ig/files/linuxfs/root/.local/share/Steam/steamapps/compatdata/$ID/pfx/drive_c/users/xuser/Documents/Horizon Zero Dawn/Saved Game/profile/graphicsconfig.ini'" | tr -s ' \t' ' ')"
getevent_ok=$(rootsh 'getevent -pl 2>/dev/null | grep -c "X-Box 360"'); [ "$getevent_ok" = 1 ] || { log "ABORT no vpad"; exit 2; }
rootsh "rm -f /data/local/tmp/gpuhold/run; (setsid sh /data/local/tmp/gpuhold.sh ${MHZ/free/watch} $MHZ < /dev/null > /dev/null 2>&1 &)"
BEFORE=$(rootsh 'ls -t /data/data/com.tencent.ig/files/logs | grep horizon | head -1')
adb -s $S shell am start -a com.droiddeck.launcher.LAUNCH_GAME -n com.tencent.ig/com.droiddeck.launcher.FrontEndActivity --es app_id 12335932010211049472 >/dev/null
t0=$(date +%s); menu=0
while [ $(( $(date +%s)-t0 )) -lt 300 ]; do
  sleep 10; d=$(shot); p=$(procs); L=$(rootsh 'ls -t /data/data/com.tencent.ig/files/logs | grep horizon | head -1')
  ex=""; [ "$L" != "$BEFORE" ] && ex=$(rootsh "tail -1 /data/data/com.tencent.ig/files/logs/$L/games/*/droiddeck-bionic.log 2>/dev/null" | grep -o "done (exit [0-9]*)")
  log "wait $(( $(date +%s)-t0 ))s dark=$d procs=$p $ex"
  [ -n "$ex" ] && { log "ABORT session ended $ex"; rootsh 'rm -f /data/local/tmp/gpuhold/run'; exit 3; }
  # main menu = picture bright on the left (dark < 30) after the game process exists for 40 s
  if [ "${p:-0}" -ge 1 ] && [ "${d:-100}" -lt 56 ] && [ $(( $(date +%s)-t0 )) -ge 60 ]; then menu=1; break; fi
done
[ $menu = 1 ] || { log "ABORT no menu"; rootsh 'rm -f /data/local/tmp/gpuhold/run'; exit 4; }
sleep 12; for k in DOWN DOWN DOWN DOWN; do pad $k 1.3; done; pad A 3.5; for k in RB RB RB RB; do pad $k 1; done; sleep 1; shot > /dev/null; cp $W/shots/w.jpg $R/$TAG-graphics.jpg
gp=$(rootsh "ps -A -o PID,ARGS | grep '[l]inker64 .*HorizonZeroDawn.exe' | head -1 | awk '{print \$1}'"); log "game pid $gp driver: $(rootsh "grep -o '/data[^ ]*freedreno[^ ]*' /proc/$gp/maps | sort -u | tr '\n' ' '")"
echo "$(rootsh "grep -o '/data[^ ]*freedreno[^ ]*' /proc/$gp/maps")" | grep -q "graphics_driver/$DRV/" || { log "ABORT wrong driver in game"; rootsh 'rm -f /data/local/tmp/gpuhold/run'; for p in $(rootsh "ps -A -o PID,ARGS | grep -i '[H]orizonZeroDawn.exe' | awk '{print \$1}'"); do rootsh "kill -9 $p"; done; adb -s $S shell am force-stop com.tencent.ig; exit 5; }
pad R3 2; tb=$(date +%s); log "benchmark started"
dark_n=0; bright_n=0
while [ $(( $(date +%s)-tb )) -lt 600 ]; do
  sleep 8; d=$(shot); log "bench $(( $(date +%s)-tb ))s dark=$d bright_n=$bright_n"
  [ "${d:-100}" -lt 45 ] && bright_n=$((bright_n+1))
  # result screen = dark again AFTER at least ~60 s of (bright) benchmark footage
  if [ $bright_n -ge 7 ] && [ "${d:-0}" -ge 65 ]; then dark_n=$((dark_n+1)); else dark_n=0; fi
  [ $dark_n -ge 2 ] && break
done
[ $dark_n -ge 2 ] || log "ABORT no result screen (bright_n=$bright_n)"
sleep 2; adb -s $S exec-out screencap -p > $R/$TAG.png; log "result screen saved $R/$TAG.png"
rootsh 'rm -f /data/local/tmp/gpuhold/run'; sleep 1
rootsh "awk -v t0=\$(date -d @$tb +%H:%M:%S 2>/dev/null || echo 00) '{print \$2}' /data/local/tmp/gpuhold/log.\$(date +%H) | sort | uniq -c | sort -rn | head -3" | tr '\n' ' ' | sed 's/^/clock histogram (this hour): /' >> $R/$TAG.txt
for p in $(rootsh "ps -A -o PID,ARGS | grep -i '[H]orizonZeroDawn.exe' | awk '{print \$1}'"); do rootsh "kill -9 $p"; done
sleep 4; adb -s $S shell am force-stop com.tencent.ig; rootsh 'sh /data/local/tmp/gpuhold.sh off' >> $R/$TAG.txt
L=$(rootsh 'ls -t /data/data/com.tencent.ig/files/logs | grep horizon | head -1'); log "upscaler: $(rootsh "grep -E '^(active|npu|api|render|output|gpu_us|htp_us|reason)=' /data/data/com.tencent.ig/files/logs/$L/upscaler.log 2>/dev/null | tail -8" | tr '\n' ' ')"
adb -s $S shell am start -n com.termux/.app.TermuxActivity >/dev/null 2>&1; log "end"
