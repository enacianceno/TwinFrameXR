#!/bin/bash
# TwinFrameXR: compila la app de la Quest sin Gradle (Git Bash en Windows). Licencia: GPL-3.0-only (LICENSE).
# Uso: bash compila.sh  -> ../build/quest/cadena.apk, firmada con TU clave. No instala nada.
# Rutas y firma: ../config.local.env (ver config.ejemplo.env) o variables de entorno.
set -e; cd "$(dirname "$0")"; export MSYS2_ARG_CONV_EXCL=""
cfg() { local v="${!1}"; [ -n "$v" ] || v=$(sed -n "s/^[[:space:]]*$1[[:space:]]*=[[:space:]]*//p" ../config.local.env 2>/dev/null | tr -d '\r' | sed 's/[[:space:]]*$//' | tail -1); [ -n "$v" ] || { echo "Falta $1: ponlo en config.local.env (ver config.ejemplo.env)" >&2; exit 1; }; echo "$v"; }
SDK=$(cygpath -m "$(cfg ANDROID_SDK)"); NDK=$SDK/ndk/$(cfg ANDROID_NDK_VERSION); BT=$SDK/build-tools/$(cfg ANDROID_BUILD_TOOLS); PF=$SDK/platforms/$(cfg ANDROID_PLATFORM)/android.jar
XH=$(cygpath -m "$(cfg OPENXR_INCLUDE)"); XL=$(cygpath -m "$(cfg OPENXR_LOADER)"); KS=$(cygpath -m "$(cfg FIRMA_ALMACEN)"); FIRMA_CLAVE=$(cfg FIRMA_CLAVE); export FIRMA_CLAVE
T=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin; G=$NDK/sources/android/native_app_glue; O=../build/quest
for f in "$T/clang.exe" "$G/android_native_app_glue.c" "$BT/aapt2.exe" "$PF" "$XH/openxr.h" "$XL" "$KS"; do [ -e "$f" ] || { echo "No existe: $f" >&2; exit 1; }; done
rm -rf $O; mkdir -p $O/lib/arm64-v8a; cp "$XL" $O/lib/arm64-v8a/libopenxr_loader.so
A="--target=aarch64-linux-android29 -O2 -fPIC -Wall"
"$T/clang.exe" $A -c "$G/android_native_app_glue.c" -o $O/glue.o
"$T/clang++.exe" $A -std=c++17 -Wno-unused-function "-I$G" "-I$XH" -I../psvr_probe/source $EXTRA -c main.cpp -o $O/main.o
"$T/clang++.exe" $A -shared -static-libstdc++ -Wl,-z,max-page-size=16384 -Wl,-u,ANativeActivity_onCreate -o $O/lib/arm64-v8a/libcadena.so $O/main.o $O/glue.o -L$O/lib/arm64-v8a -lopenxr_loader -landroid -laaudio -ljnigraphics -llog -lEGL -lGLESv3
N=$(sed -n "s/^nombre=//p" assets/marca.txt | tr -d "\r"); sed "s/android:label=\"[^\"]*\"/android:label=\"$N\"/" AndroidManifest.xml > $O/AndroidManifest.xml      # el nombre sale de assets/marca.txt
"$BT/aapt2.exe" link -o $O/a.apk --manifest $O/AndroidManifest.xml -A assets -I "$PF"
(cd $O && "$BT/aapt.exe" add -0 so a.apk lib/arm64-v8a/libcadena.so lib/arm64-v8a/libopenxr_loader.so > /dev/null)
"$BT/zipalign.exe" -f -p 4 $O/a.apk $O/b.apk
java -jar "$BT/lib/apksigner.jar" sign --ks "$KS" --ks-pass env:FIRMA_CLAVE --out $O/cadena.apk $O/b.apk
java -jar "$BT/lib/apksigner.jar" verify $O/cadena.apk && sha256sum $O/cadena.apk && "$BT/aapt.exe" list $O/cadena.apk
