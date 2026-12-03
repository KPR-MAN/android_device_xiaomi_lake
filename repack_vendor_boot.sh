#!/bin/bash
# Keep the stock platform ramdisk fragment (kernel modules / first-stage init) and swap ONLY the recovery fragment.
# usage: ./repack_vendor_boot.sh stock_vendor_boot.img ramdisk-recovery.(cpio|lz4|gz) [out.img]
# needs: magiskboot (+ lz4 for .lz4 input)
set -e
STOCK=$(realpath "$1"); RD=$(realpath "$2"); OUT=$(realpath -m "${3:-vendor_boot_twrp.img}")
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
cp "$STOCK" "$W/vb.img"; cd "$W"
magiskboot unpack vb.img >/dev/null 2>&1 || true  # returns nonzero on AVB-footer images
[ -f vendor_ramdisk/recovery.cpio ] || { echo "stock image has no recovery ramdisk fragment"; exit 1; }
case "$RD" in
  *.lz4) lz4 -dc "$RD" > vendor_ramdisk/recovery.cpio ;;
  *.gz)  gzip -dc "$RD" > vendor_ramdisk/recovery.cpio ;;
  *)     cp "$RD" vendor_ramdisk/recovery.cpio ;;
esac
magiskboot repack vb.img "$OUT" >/dev/null 2>&1 || true
[ -s "$OUT" ] || { echo "repack failed"; exit 1; }
echo "wrote $OUT ($(stat -c %s "$OUT") bytes)"
