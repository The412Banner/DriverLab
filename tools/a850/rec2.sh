#!/system/bin/sh
# rec2.sh DRV(sys|<drv dir>) CASELIST OUTDIR : one deqp-vk per case, dlrec .rd.gz per case, named by case
cd /data/local/tmp/dl
D=$1; L=$2; O=$3; mkdir -p $O
export HOME=/data/local/tmp/dl/cache TMPDIR=/data/local/tmp/dl/cache
SHIM=""
if [ "$D" != sys ]; then
  export DRIVERLAB_VK_DRIVER=/data/local/tmp/dl/drv/$D/libvulkan_freedreno.so
  export MESA_SHADER_CACHE_DIR=/data/local/tmp/dl/cache/mesa-rec-$D
  SHIM=--deqp-vk-library-path=/data/local/tmp/dl/libdlvkshim.so
fi
: > $O/results.txt
while read -r C; do
  [ -z "$C" ] && continue
  if [ "$D" = sys ]; then PRE="LD_PRELOAD=/data/local/tmp/dl/libdlrec.so DLREC_PATH=$O/$C.rd.gz DLREC_TESTNAME=$C"
  else PRE="FD_RD_DUMP=combine FD_RD_DUMP_PATH=$O FD_RD_DUMP_TESTNAME=$C"; fi
  env $PRE \
    ./deqp-vk "--deqp-case=$C" --deqp-log-filename=$O/$C.qpa --deqp-archive-dir=/data/local/tmp/dl/cts \
    --deqp-surface-type=pbuffer --deqp-log-images=disable --deqp-log-shader-sources=disable --deqp-shadercache=disable \
    --deqp-crashhandler=enable $SHIM > $O/$C.out 2>&1
  R=$(grep -o -E "(Pass|Fail|NotSupported|QualityWarning|CompatibilityWarning|InternalError|Crash|Timeout|ResourceError) \(" $O/$C.out | head -1 | cut -d' ' -f1)
  echo "${R:-none} $C" >> $O/results.txt
done < $L
echo ALLDONE >> $O/results.txt
