#!/bin/bash
# TwinFrameXR: compila la app de la PS4 (el lanzador) y hace el paquete (Git Bash en Windows). Licencia: GPL-3.0-only (LICENSE).
# Uso: bash compila.sh  -> TwinFrameXR_lanzador.pkg. No instala nada. Rutas: ../config.local.env
set -e; export MSYS2_ARG_CONV_EXCL='--value'; cd "$(dirname "$0")"
cfg() { local v="${!1}"; [ -n "$v" ] || v=$(sed -n "s/^[[:space:]]*$1[[:space:]]*=[[:space:]]*//p" ../config.local.env 2>/dev/null | tr -d '\r' | sed 's/[[:space:]]*$//' | tail -1); [ -n "$v" ] || { echo "Falta $1: ponlo en config.local.env" >&2; exit 1; }; echo "$v"; }
OO=$(cygpath -m "$(cfg OO_PS4_TOOLCHAIN)"); export OO_PS4_TOOLCHAIN=$OO; W=$OO/bin/windows; LB=$(cygpath -m "$(cfg LLVM_BIN)"); C=../psvr_probe/source
X=$OO/samples/graphics; mkdir -p sce_module sce_sys/about; cp $X/sce_module/libc.prx $X/sce_module/libSceFios2.prx sce_module/; cp $X/sce_sys/about/right.sprx sce_sys/about/      # los tres vienen con OpenOrbis
V=1.04; TID=TFXR00001; CID=IV0000-TFXR00001_00-TWINFRAMEXR00000; rm -rf build; mkdir -p build
"$LB/clang.exe" --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -Wall -Wextra -Wno-parentheses -D__PS4__=1 -D_BSD_SOURCE=1 -D__BSD_VISIBLE=1 -isysroot "$OO" -isystem "$OO/include" -I$C -c main.c -o build/main.o
"$LB/ld.lld.exe" -m elf_x86_64 -pie --script "$OO/link.x" --eh-frame-hdr -L"$OO/lib" build/main.o -lc -lkernel -lSceVideoOut -lSceUserService -lSceSystemService -lSceLncUtil "$OO/lib/crt1.o" -o build/lanzador.elf
(cd build && "$W/create-fself.exe" -in=lanzador.elf -out=lanzador.oelf --eboot eboot.bin --paid 0x3800000000000011)
cp build/eboot.bin eboot.bin; S=sce_sys/param.sfo; rm -f $S; P="$W/PkgTool.Core.exe"; "$P" sfo_new $S; e() { "$P" sfo_setentry $S "$1" --type "$2" --maxsize "$3" --value "$4"; }
e APP_TYPE Integer 4 1; e APP_VER Utf8 8 0$V; e ATTRIBUTE Integer 4 0; e CATEGORY Utf8 4 gde; e CONTENT_ID Utf8 48 $CID; e DOWNLOAD_DATA_SIZE Integer 4 0; e SYSTEM_VER Integer 4 0; e TITLE Utf8 128 TwinFrameXR; e TITLE_ID Utf8 12 $TID; e VERSION Utf8 8 0$V
"$W/create-gp4.exe" -out pkg.gp4 --content-id=$CID --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libc.prx sce_module/libSceFios2.prx"
"$P" pkg_build pkg.gp4 .; mv $CID.pkg TwinFrameXR_lanzador.pkg; rm -f eboot.bin; ls -la *.pkg; sha256sum *.pkg
