#!/system/bin/sh
# MTK regulator-vibrator LED: the transient trigger never switches the motor off,
# TWRP only writes duration+activate. Emulate the timer: switch off shortly after it turns on.
L=/sys/class/leds/vibrator
echo transient > $L/trigger
while true; do
  if [ "$(cat $L/brightness)" != "0" ]; then
    sleep 0.06
    echo 0 > $L/brightness
    echo transient > $L/trigger
  fi
  sleep 0.02
done
