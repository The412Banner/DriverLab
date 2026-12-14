#!/system/bin/sh
# bench.sh OUT ROUNDS "cfg1 cfg2 ..." [scenes] : DriverLab speed scenes, GPU held at one clock level by a 0.2 s loop
# cfg = sys | <drvdir>[:ENV=VAL[,ENV=VAL]]   e.g. exp:TU_A850_EXP=1
cd /data/local/tmp/dl/malu
O=$1; N=$2; CFGS=$3; SC=${4:-cube,fill,texture,geometry,draws,passes,compute,bandwidth,pipelines,card}
MHZ=${MHZ:-1126}; K=/sys/class/kgsl/kgsl-3d0
mkdir -p $O; export HOME=/data/local/tmp/dl/cache TMPDIR=/data/local/tmp/dl/cache
echo $(cat $K/min_pwrlevel) $(cat $K/max_pwrlevel) $(cat $K/min_clock_mhz) $(cat $K/max_clock_mhz) > $O/gpu.orig
touch $O/hold
( while [ -e $O/hold ]; do
    [ "$(cat $K/max_clock_mhz)" != $MHZ ] && echo $MHZ > $K/max_clock_mhz
    [ "$(cat $K/min_clock_mhz)" != $MHZ ] && echo $MHZ > $K/min_clock_mhz
    sleep 0.2
  done ) &
free(){ rm -f $O/hold; sleep 0.5; read a b c d < $O/gpu.orig; echo $c > $K/min_clock_mhz; echo $d > $K/max_clock_mhz; echo $b > $K/max_pwrlevel; echo $a > $K/min_pwrlevel; }
trap free EXIT
r=0
while [ $r -lt $N ]; do r=$((r+1))
  for c in $CFGS; do
    d=${c%%:*}; e=""; [ "$c" != "$d" ] && e=$(echo ${c#*:} | tr ',' ' ')
    for s in $(echo $SC | tr ',' ' '); do
      if [ $d = sys ]; then env $e ./dlbench --scenes $s --seconds 4 --warmup 1 > $O/cur.txt 2>&1 &
      else env $e DRIVERLAB_VK_DRIVER=/data/local/tmp/dl/drv/$d/libvulkan_freedreno.so MESA_SHADER_CACHE_DIR=/data/local/tmp/dl/cache/mesa-b-$d ./dlbench --vk-lib /data/local/tmp/dl/libdlvkshim.so --scenes $s --seconds 4 --warmup 1 > $O/cur.txt 2>&1 & fi
      p=$!; sleep 3; c1=$(cat $K/gpuclk); sleep 1; c2=$(cat $K/gpuclk); wait $p
      res=$(grep "DLBENCH result" $O/cur.txt | head -1)
      echo "r$r $c $s clk=$c1/$c2 tpl=$(cat $K/thermal_pwrlevel) skin=$(cat /sys/class/thermal/thermal_zone73/temp) ${res:-NORESULT $(tail -1 $O/cur.txt)}" >> $O/results.txt
    done
  done
done
free; echo ALLDONE >> $O/results.txt
