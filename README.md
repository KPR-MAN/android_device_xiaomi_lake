# OrangeFox device tree for Redmi 14C / POCO C75 / Redmi A3 Pro (lake)

# Supported devices

| Device | Status |
|---|---|
| Xiaomi POCO C75 (4G) | Tested |
| Xiaomi Redmi 14C (4G) | Untested (same codename and firmware) |
| Xiaomi Redmi A3 Pro (Turkey) | Untested (same codename and firmware) |

The 5G models (Redmi 14C 5G, POCO C75 5G) are different devices and are **not** supported.

# Maintainers
- [KPR-MAN (K-MAX)](https://github.com/KPR-MAN) - developer

# Device Specifications

| Basic                        | Spec Sheet                                                                    |
| ---------------------------: | :-----------------------------------------------------------------------------|
| Model                        | Xiaomi Redmi 14C / POCO C75 / Redmi A3 Pro (4G)                               |
| Device codename              | lake                                                                          |
| Chipset                      | MediaTek Helio G81 Ultra (MT6769), 12 nm                                      |
| CPU                          | Octa-core (2x 2.0 GHz Cortex-A75 & 6x 1.8 GHz Cortex-A55)                     |
| GPU                          | Mali-G52 MC2                                                                  |
| Memory                       | 6 GB / 8 GB RAM                                                               |
| Shipped OS                   | Android 14 (HyperOS)                                                          |
| Storage                      | 128 GB / 256 GB (eMMC 5.1)                                                    |
| SIM                          | Dual Nano-SIM                                                                 |
| MicroSD                      | Yes, microSDXC (dedicated slot)                                               |
| Battery                      | 5160 mAh Li-ion (non-removable), 18W wired, PD                                |
| Dimensions                   | 171.9 x 77.8 x 8.2 mm                                                         |
| Weight                       | 204 g                                                                         |
| Display                      | 6.88" 720x1640 pixels, IPS LCD, 120Hz (~260 ppi)                              |
| Rear Camera                  | 50 MP, f/1.8, PDAF                                                            |
| Front Camera                 | 13 MP, f/2.0                                                                  |
| Fingerprint                  | side-mounted                                                                  |
| Sensors                      | accelerometer, compass, virtual proximity sensing                             |
| Extras                       | Loudspeaker, 3.5mm jack, FM radio, NFC (region dependent), USB Type-C 2.0     |

Specifications from [GSMArena](https://www.gsmarena.com/xiaomi_poco_c75-13435.php).

# Tree information

| | |
|---|---|
| Device | Xiaomi Redmi 14C / POCO C75 / Redmi A3 Pro (`lake`) |
| Partitioning | A/B, dynamic partitions (`super`) |
| Recovery location | `vendor_boot` (header v4, recovery fragment) |
| Kernel | prebuilt GKI 6.6.118-android15-8-ge56cf6b09cca, stored in `boot` |
| Encryption | FBE v2 (aes-256-xts) with metadata encryption |
| OrangeFox branch | `fox_12.1` |

# Checks
Blocking checks
- [x] Correct screen/recovery size
- [x] Working Touch, screen
- [x] Backup to internal/microSD
- [x] Restore from internal/microSD
- [x] reboot to system
- [x] ADB

Medium checks
- [x] update.zip sideload
- [x] UI colors (red/blue inversions)
- [x] Screen goes off and on
- [x] F2FS/EXT4 Support, exFAT/NTFS where supported
- [x] all important partitions listed in mount/backup lists
- [x] backup/restore to/from external (USB-OTG) storage
- [x] decrypt /data
- [x] Correct date

Minor checks
- [x] MTP export
- [x] reboot to bootloader
- [x] reboot to recovery
- [x] poweroff
- [x] battery level
- [x] temperature
- [x] encrypted backups
- [x] input devices via USB (USB-OTG) - keyboard, mouse and disks
- [x] set brightness
- [x] vibrate
- [x] screenshot
- [x] partition SD card

# Building

Sync the OrangeFox 12.1 sources with the [OrangeFox sync script](https://gitlab.com/OrangeFox/sync), then, inside the source tree:

```sh
git clone https://github.com/KPR-MAN/android_device_xiaomi_lake -b fox_12.1 device/xiaomi/lake
export FOX_BUILD_DEVICE=lake
source build/envsetup.sh
export ALLOW_MISSING_DEPENDENCIES=true
lunch twrp_lake-eng
mka adbd vendorbootimage
```

The OrangeFox build variables are in `vendorsetup.sh`. The result is `out/target/product/lake/vendor_boot.img`
and the OrangeFox installer zip. The TWRP version of this tree is on the `twrp-12.1` branch.

# Installing

```sh
fastboot flash vendor_boot vendor_boot.img
fastboot reboot recovery
```

`vendor_boot` is also used for the normal boot, so this replaces the stock one for that too.

# Notes

- `prebuilt/vendor_ramdisk` has the stock vendor kernel modules, their load lists and the
  first-stage `fstab.mt6768`, taken from the stock `vendor_boot`. `device.mk` copies them into the
  platform ramdisk of the built image, so recovery can bring up the display, touch and storage.
  `modules.load.recovery` is the list first-stage init loads in recovery. The modules and load
  lists are unchanged. In the fstab, `avb_keys=` (Google's GSI public keys) is removed from the
  `system` and `system_ext` lines, so custom and GSI systems signed with other keys can boot.
- `recovery/root` holds the files needed for decryption and input in recovery: the keymaster and
  gatekeeper HALs with the TEEI (Beanpod) daemon and trusted applications, the touchscreen modules
  that recovery would not otherwise load (`init.recovery.touch.rc`), and the haptics helper.
- `TW_SKIP_ADDITIONAL_FSTAB` stops OrangeFox from using the vendor fstab copy. That copy has the `check`
  flag on `/data`, which made vold run `fsck.f2fs` for about 65 s on every boot. `recovery.fstab`
  has its own `/data` line in fs_mgr format, without `check`, for the metadata decryption options.
- `tools/` holds the sources of the helpers shipped prebuilt in `recovery/root`, see `tools/README.md`.

# Sources

The vendor blobs, kernel modules and firmware files come from the global stock firmware
`OS3.0.307.0.WGTMIXM`.

# Development

This tree was developed with AI assistance (Claude by Anthropic). It was tested on a real POCO C75.

# License

Apache License 2.0, see `LICENSE`. Prebuilt vendor binaries under `recovery/root/vendor` and
`prebuilt/vendor_ramdisk` come from the stock firmware and keep their original licenses.
