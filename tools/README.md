# tools

Sources of the helpers that are shipped as prebuilt binaries under `recovery/root`.

| Source | Shipped as | Purpose |
|---|---|---|
| `vibhelper/vibhelper.c` | `recovery/root/system/bin/vibhelper` | Haptics: the vibrator is a leds-class device whose timer never switches the motor off, so this helper drives it for the requested duration. Started from `init.recovery.mt6768.rc`. |
| `gkproxy/mkkr.c` | `recovery/root/system/bin/mkkr` | Creates the session and `fscrypt` keyrings that decryption needs. Started from `init.recovery.keyring.rc`. |
| `gkproxy/gkproxy.cpp` | `recovery/root/system/lib64/hw/android.hardware.gatekeeper@1.0-impl.so` | HIDL `IGatekeeper@1.0` passthrough implementation that forwards to the device's AIDL gatekeeper HAL. |

`vibhelper` and `mkkr` are static aarch64 binaries built with the Android NDK (API 31). `gkproxy` is built
as a shared library against generated HIDL headers.
