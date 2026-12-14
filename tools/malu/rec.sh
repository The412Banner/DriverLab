#!/system/bin/sh
# rec.sh CASELIST OUTDIR [rec|norec] : one deqp-vk process per case on the System driver; .rd per case (rec)
cd /data/local/tmp/dl
L=$1; O=$2; M=${3:-rec}
mkdir -p $O
export HOME=/data/local/tmp/dl/cache TMPDIR=/data/local/tmp/dl/cache
: > $O/results.txt
i=0
while read -r C; do
  [ -z "$C" ] && continue
  i=$((i+1))
  if [ "$M" = rec ]; then
    env LD_PRELOAD=/data/local/tmp/dl/libdlrec.so DLREC_PATH=$O/$i.rd.gz DLREC_TESTNAME="$C" \
      ./deqp-vk "--deqp-case=$C" --deqp-log-filename=$O/$i.qpa --deqp-archive-dir=/data/local/tmp/dl/cts \
      --deqp-surface-type=pbuffer --deqp-log-images=disable --deqp-log-shader-sources=enable --deqp-shadercache=disable \
      --deqp-crashhandler=enable > $O/$i.out 2>&1
  else
    ./deqp-vk "--deqp-case=$C" --deqp-log-filename=$O/$i.qpa --deqp-archive-dir=/data/local/tmp/dl/cts \
      --deqp-surface-type=pbuffer --deqp-log-images=disable --deqp-log-shader-sources=enable --deqp-shadercache=disable \
      --deqp-crashhandler=enable > $O/$i.out 2>&1
  fi
  R=$(grep -o -E "(Pass|Fail|NotSupported|QualityWarning|CompatibilityWarning|InternalError|Crash|Timeout|ResourceError) \(" $O/$i.out | head -1 | cut -d' ' -f1)
  echo "$i ${R:-none} $C" >> $O/results.txt
done < $L
echo ALLDONE >> $O/results.txt
