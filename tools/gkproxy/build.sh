set -e
cd /tmp/gk
N=/opt/android-ndk/toolchains/llvm/prebuilt/linux-x86_64
rm -rf cxx; mkdir -p cxx; cp -r $N/sysroot/usr/include/c++/v1 cxx/v1
sed -i 's/__ndk1/__1/g' cxx/v1/__config_site
grep -rl "__ndk1" cxx/v1 | head -3 || true
INCS=""; for d in gen/*/gen; do INCS="$INCS -I$d"; done
$N/bin/aarch64-linux-android31-clang++ -std=c++17 -O2 -fno-rtti -fno-exceptions -fPIC -shared -nostdinc++ -isystem cxx/v1 $INCS \
  -idirafter inc -idirafter inc/libhwbinder -w -ferror-limit=5 \
  gkproxy.cpp -o android.hardware.gatekeeper@1.0-impl.so -nostdlib++ -lbinder_ndk -llog \
  -Wl,--no-undefined-version -Wl,-soname,android.hardware.gatekeeper@1.0-impl.so -Wl,--unresolved-symbols=ignore-all
for l in android.hardware.gatekeeper@1.0.so libhidlbase.so libutils.so libcutils.so libbase.so libc++.so; do patchelf --add-needed $l android.hardware.gatekeeper@1.0-impl.so; done
llvm-readelf -d android.hardware.gatekeeper@1.0-impl.so | grep -E "NEEDED|SONAME"
llvm-readelf --dyn-syms android.hardware.gatekeeper@1.0-impl.so | grep -E "HIDL_FETCH|UND.*(hidl|Status|libc\+\+)" | head -10
