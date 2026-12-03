#!/bin/bash
# Keep the stock platform ramdisk fragment (kernel modules / first-stage) and swap ONLY the recovery fragment
# usage: ./repack_vendor_boot.sh stock_vendor_boot.img ramdisk-recovery.cpio|.lz4|.img  [out.img]
set -e
STOCK=$1; RD=$2; OUT=${3:-vendor_boot_twrp.img}
W=$(mktemp -d); cp "$STOCK" "$W/vb.img"; cd "$W"
magiskboot unpack vb.img >/dev/null
case "$RD" in /*) ;; *) RD="$OLDPWD/$RD";; esac
case "$RD" in
  *.lz4) lz4 -dc "$RD" > vendor_ramdisk/recovery.cpio ;;
  *.gz)  gzip -dc "$RD" > vendor_ramdisk/recovery.cpio ;;
  *)     cp "$RD" vendor_ramdisk/recovery.cpio ;;
esac
magiskboot repack vb.img "$OLDPWD/$OUT"
echo "wrote $OUT"
