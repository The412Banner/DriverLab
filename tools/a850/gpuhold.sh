#!/system/bin/sh
# gpuhold.sh on MHZ | off : hold the GPU clock (min=max MHz) with a 0.2 s loop; off restores the phone's limits
K=/sys/class/kgsl/kgsl-3d0; D=/data/local/tmp/gpuhold; mkdir -p $D
case "$1" in
on) M=${2:-1126}; [ -f $D/orig ] || echo $(cat $K/min_pwrlevel) $(cat $K/max_pwrlevel) > $D/orig
    touch $D/run; ( while [ -e $D/run ]; do
      [ "$(cat $K/max_clock_mhz)" != $M ] && echo $M > $K/max_clock_mhz
      [ "$(cat $K/min_clock_mhz)" != $M ] && echo $M > $K/min_clock_mhz
      echo "$(date +%T) $(cat $K/gpuclk) $(cat /sys/class/thermal/thermal_zone73/temp) $(cat $K/gpu_busy_percentage)" >> $D/log.$(date +%H)
      sleep 0.2; done ) < /dev/null > /dev/null 2>&1 &
    echo on $M;;
watch) touch $D/run; ( while [ -e $D/run ]; do echo "$(date +%T) $(cat $K/gpuclk) $(cat /sys/class/thermal/thermal_zone73/temp) $(cat $K/gpu_busy_percentage) $(cat /sys/devices/system/cpu/cpufreq/policy6/scaling_cur_freq)" >> $D/log.$(date +%H); sleep 0.5; done ) < /dev/null > /dev/null 2>&1 &
    echo watching;;
off) rm -f $D/run; sleep 0.5; echo 125 > $K/min_clock_mhz; echo 1450 > $K/max_clock_mhz
    [ -f $D/orig ] && { read a b < $D/orig; echo $b > $K/max_pwrlevel; echo $a > $K/min_pwrlevel; rm $D/orig; }
    echo off: $(cat $K/min_clock_mhz) $(cat $K/max_clock_mhz) $(cat $K/min_pwrlevel) $(cat $K/max_pwrlevel);;
esac
