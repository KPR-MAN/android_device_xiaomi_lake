#!/system/bin/sh
# Thermal zone numbers depend on driver load order, so find the CPU sensor by name.
for zone in /sys/class/thermal/thermal_zone*; do
    if [ "$(cat $zone/type)" = mtktscpu ]; then
        ln -sf $zone/temp /dev/cputemp
    fi
done
