#
#	This file is part of the OrangeFox Recovery Project
# 	Copyright (C) 2020-2021 The OrangeFox Recovery Project
# 	Copyright (C) 2026 KPR-MAN (lake)
#
#	OrangeFox is free software: you can redistribute it and/or modify
#	it under the terms of the GNU General Public License as published by
#	the Free Software Foundation, either version 3 of the License, or
#	any later version.
#
#	OrangeFox is distributed in the hope that it will be useful,
#	but WITHOUT ANY WARRANTY; without even the implied warranty of
#	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#	GNU General Public License for more details.
#
# 	This software is released under GPL version 3 or any later version.
#	See <http://www.gnu.org/licenses/>.
#
# 	Please maintain this if you use this script or any part of it
#
FDEVICE="lake"

fox_get_target_device() {
local chkdev=$(echo "$BASH_SOURCE" | grep -w \"$FDEVICE\")
   if [ -n "$chkdev" ]; then
      FOX_BUILD_DEVICE="$FDEVICE"
   else
      chkdev=$(set | grep BASH_ARGV | grep -w \"$FDEVICE\")
      [ -n "$chkdev" ] && FOX_BUILD_DEVICE="$FDEVICE"
   fi
}

if [ -z "$1" -a -z "$FOX_BUILD_DEVICE" ]; then
   echo "** WARNING **: Always set FOX_BUILD_DEVICE to the device codename before starting to build for any device!"
   fox_get_target_device
fi

if [ "$1" = "$FDEVICE" -o "$FOX_BUILD_DEVICE" = "$FDEVICE" ]; then
        # Language
              export TW_DEFAULT_LANGUAGE="en"

        # Building
              export LC_ALL="C"
              export FOX_MANIFEST_VER="12.1"
              export ALLOW_MISSING_DEPENDENCIES=true
              export FOX_TARGET_DEVICES="lake"

        # A/B + Virtual A/B (launch_with_vendor_ramdisk, boot header v4) with the recovery in vendor_boot
        # (the installer then swaps only the recovery ramdisk fragment of the current vendor_boot)
              export FOX_AB_DEVICE="1"
              export FOX_VIRTUAL_AB_DEVICE="1"
              export FOX_VENDOR_BOOT_RECOVERY="1"

        # Partitions
              export FOX_RECOVERY_SYSTEM_PARTITION="/dev/block/mapper/system"
              export FOX_RECOVERY_VENDOR_PARTITION="/dev/block/mapper/vendor"
              export OF_IGNORE_LOGICAL_MOUNT_ERRORS="1"

        # ROM flashing
              export OF_NO_TREBLE_COMPATIBILITY_CHECK="1"

        # Screen: 720x1640 with a centre water-drop notch (20.5:9, so 20.5 * 120)
              export OF_SCREEN_H=2460
              export OF_HIDE_NOTCH=1
              export OF_CLOCK_POS=1

        # Flashlight: OrangeFox appends /brightness to OF_FL_PATH1 and expects a LED-class directory, but this
        # phone's torch is one GPIO file (flashlights_ocp8132/torch_brightness), so the button is hidden
              export OF_FLASHLIGHT_ENABLE=0

        # Maintainer
              export OF_MAINTAINER="KPR-MAN"

    # let's see what are our build VARs
    if [ -n "$FOX_BUILD_LOG_FILE" -a -f "$FOX_BUILD_LOG_FILE" ]; then
       export | grep "FOX" >> $FOX_BUILD_LOG_FILE
       export | grep "OF_" >> $FOX_BUILD_LOG_FILE
       export | grep "TARGET_" >> $FOX_BUILD_LOG_FILE
       export | grep "TW_" >> $FOX_BUILD_LOG_FILE
    fi
fi
#
