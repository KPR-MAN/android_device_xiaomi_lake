# TWRP device tree for POCO C75 (lake)

| | |
|---|---|
| Device | Xiaomi POCO C75 (`lake`) |
| SoC | MediaTek MT6768 |
| Partitioning | A/B, dynamic partitions (`super`) |
| Recovery location | `vendor_boot` (header v4, recovery fragment) |
| Kernel | prebuilt GKI 6.6, stored in `boot` |
| Encryption | FBE v2 (aes-256-xts) with metadata encryption |
| TWRP branch | `twrp-12.1` |

## Building

Inside a TWRP `twrp-12.1` source tree:

```sh
git clone <this repository> device/xiaomi/lake
source build/envsetup.sh
lunch twrp_lake-eng
mka vendorbootimage
```

The result is `out/target/product/lake/vendor_boot.img`. It is flashable as built.

## Installing

```sh
fastboot flash vendor_boot vendor_boot.img
fastboot reboot recovery
```

## Notes

- `prebuilt/vendor_ramdisk` holds the stock vendor kernel modules, their load lists
  (`modules.load.recovery` is what first-stage init loads in recovery) and the first-stage
  `fstab.mt6768`, copied unchanged from the stock `vendor_boot`. They are copied into the platform
  fragment of the built image through `PRODUCT_COPY_FILES` in `device.mk`.
- `recovery/root` holds the files needed for decryption and input in recovery: the keymaster and
  gatekeeper HALs with the Trustonic TEE daemon and trusted applications, the touchscreen modules
  that recovery would not otherwise load (`init.recovery.touch.rc`), and the haptics helper.
- `TW_SKIP_ADDITIONAL_FSTAB` makes decryption use `recovery.fstab`. The vendor fstab copy has a `check`
  flag that ran `fsck.f2fs` on `/data` on every boot.
- `tools/` holds the sources of the small helpers shipped prebuilt in `recovery/root`
  (`vibhelper`, `mkkr`) and of the gatekeeper proxy.

## License

Apache License 2.0, see `LICENSE`. Prebuilt vendor binaries under `recovery/root/vendor` and
`prebuilt/vendor_ramdisk` come from the stock firmware and keep their original licenses.
