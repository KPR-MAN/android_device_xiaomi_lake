#!/bin/bash
# Turn a CI release (vendor_boot.img with ONLY the recovery fragment) into a flashable image:
# keeps the stock platform ramdisk fragment (first-stage kernel modules) and swaps in the CI recovery fragment.
# usage: tools/ci_repack.sh [release-tag|latest] [stock_vendor_boot.img] [out.img]
set -e
TAG=${1:-latest}; STOCK=${2:-$HOME/Projects/lake_tree/stock_vendor_boot_a.img}; OUT=${3:-$HOME/Downloads/vendor_boot_ci.img}
HERE=$(dirname "$(realpath "$0")"); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
cd "$W"
if [ "$TAG" = latest ]; then gh release download -R KPR-MAN/lake_recovery -p vendor_boot.img
else gh release download "$TAG" -R KPR-MAN/lake_recovery -p vendor_boot.img; fi
magiskboot unpack vendor_boot.img >/dev/null 2>&1 || true
[ -f vendor_ramdisk/recovery.cpio ] || { echo "CI image has no recovery fragment"; exit 1; }
"$HERE/../repack_vendor_boot.sh" "$STOCK" vendor_ramdisk/recovery.cpio "$OUT"
