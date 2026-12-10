# TWRP device tree for POCO C75 (lake)

| | |
|---|---|
| Device | Xiaomi POCO C75 (`lake`) |
| SoC | MediaTek MT6769 |
| Partitioning | A/B, dynamic partitions (`super`) |
| Recovery location | `vendor_boot` (header v4, recovery fragment) |
| Kernel | prebuilt GKI 6.6.118-android15-8-ge56cf6b09cca, stored in `boot` |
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

`vendor_boot` is also used for the normal boot, so this replaces the stock one for that too.

## Notes

- `prebuilt/vendor_ramdisk` has the stock vendor kernel modules, their load lists and the
  first-stage `fstab.mt6768`, taken from the stock `vendor_boot`. `device.mk` copies them into the
  platform ramdisk of the built image, so recovery can bring up the display, touch and storage.
  `modules.load.recovery` is the list first-stage init loads in recovery. The modules and load
  lists are unchanged. In the fstab, `avb_keys=` (Google's GSI public keys) is removed from the
  `system` and `system_ext` lines, so custom and GSI systems signed with other keys can boot.
- `recovery/root` holds the files needed for decryption and input in recovery: the keymaster and
  gatekeeper HALs with the TEEI (Beanpod) daemon and trusted applications, the touchscreen modules
  that recovery would not otherwise load (`init.recovery.touch.rc`), and the haptics helper.
- `TW_SKIP_ADDITIONAL_FSTAB` stops TWRP from using the vendor fstab copy. That copy has the `check`
  flag on `/data`, which made vold run `fsck.f2fs` for about 65 s on every boot. `recovery.fstab`
  has its own `/data` line in fs_mgr format, without `check`, for the metadata decryption options.
- `tools/` holds the sources of the helpers shipped prebuilt in `recovery/root`, see `tools/README.md`.

## Sources

The vendor blobs, kernel modules and firmware files come from the global stock firmware
`OS3.0.307.0.WGTMIXM`.

## Development

This tree was developed with AI assistance (Claude by Anthropic). It was tested on a real POCO C75.

## License

Apache License 2.0, see `LICENSE`. Prebuilt vendor binaries under `recovery/root/vendor` and
`prebuilt/vendor_ramdisk` come from the stock firmware and keep their original licenses.
