#
# Copyright (C) 2026 The Android Open Source Project
# Copyright (C) 2026 The TWRP Open Source Project
#
# SPDX-License-Identifier: Apache-2.0
#

LOCAL_PATH := device/xiaomi/lake

# A/B
AB_OTA_UPDATER := true
AB_OTA_PARTITIONS += boot vendor_boot vbmeta vbmeta_system vbmeta_vendor dtbo init_boot

PRODUCT_PACKAGES += \
    update_engine \
    update_engine_sideload \
    update_verifier

PRODUCT_PACKAGES_DEBUG += update_engine_client

# Dynamic partitions
PRODUCT_USE_DYNAMIC_PARTITIONS := true

# fastbootd
PRODUCT_PACKAGES += \
    android.hardware.fastboot@1.1-impl-mock \
    fastbootd

# Boot control HAL
PRODUCT_PACKAGES += \
    android.hardware.boot@1.2-impl \
    android.hardware.boot@1.2-impl.recovery

# Health HAL
PRODUCT_PACKAGES += \
    android.hardware.health@2.1-impl \
    android.hardware.health@2.1-service

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += $(LOCAL_PATH)

# Vendor ramdisk (platform fragment of vendor_boot): the stock vendor kernel modules with their load lists
# (modules.load.recovery is what first-stage init loads in recovery) and the first-stage fstab.
# Copied verbatim from the stock vendor_boot so the image built from this tree is flashable as is.
VENDOR_RAMDISK_PREBUILT := $(LOCAL_PATH)/prebuilt/vendor_ramdisk
PRODUCT_COPY_FILES += $(foreach f,$(wildcard $(VENDOR_RAMDISK_PREBUILT)/lib/modules/*),$(f):$(TARGET_COPY_OUT_VENDOR_RAMDISK)/lib/modules/$(notdir $(f)))
PRODUCT_COPY_FILES += $(VENDOR_RAMDISK_PREBUILT)/first_stage_ramdisk/fstab.mt6768:$(TARGET_COPY_OUT_VENDOR_RAMDISK)/first_stage_ramdisk/fstab.mt6768
