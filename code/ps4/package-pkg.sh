#!/usr/bin/env bash
set -euo pipefail
BUILD_DIR="$1"
TOOLCHAIN="$2"
ELF_FILE="$3"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
BIN="$TOOLCHAIN/bin/linux"
STAGE="$BUILD_DIR/pkg_stage"
rm -rf "$STAGE" && mkdir -p "$STAGE/sce_sys/about" "$STAGE/sce_module"
cp "$TOOLCHAIN/samples/hello_world/sce_module/libc.prx" "$STAGE/sce_module/libc.prx"
cp "$TOOLCHAIN/samples/hello_world/sce_module/libSceFios2.prx" "$STAGE/sce_module/libSceFios2.prx"
"$BIN/create-fself" -in="$ELF_FILE" -out="$BUILD_DIR/wop.oelf" --eboot "$STAGE/eboot.bin" --paid 0x3800000000000011
cp "$STAGE/eboot.bin" "$BUILD_DIR/eboot.bin"
cp "$TOOLCHAIN/samples/hello_world/sce_sys/about/right.sprx" "$STAGE/sce_sys/about/right.sprx"
cp "$ROOT/misc/ps5/icon0.png" "$STAGE/sce_sys/icon0.png"
SFO="$STAGE/sce_sys/param.sfo"
"$BIN/PkgTool.Core" sfo_new "$SFO"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" APP_TYPE --type Integer --maxsize 4 --value 1
"$BIN/PkgTool.Core" sfo_setentry "$SFO" APP_VER --type Utf8 --maxsize 8 --value "01.71"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" ATTRIBUTE --type Integer --maxsize 4 --value 0x00000042
"$BIN/PkgTool.Core" sfo_setentry "$SFO" ATTRIBUTE2 --type Integer --maxsize 4 --value 0x00000002
"$BIN/PkgTool.Core" sfo_setentry "$SFO" CATEGORY --type Utf8 --maxsize 4 --value "gd"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" CONTENT_ID --type Utf8 --maxsize 48 --value "IV0000-CUSA99517_00-WORLDOFPADMAN000"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SYSTEM_VER --type Integer --maxsize 4 --value 0
"$BIN/PkgTool.Core" sfo_setentry "$SFO" TITLE --type Utf8 --maxsize 128 --value "World of Padman"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" TITLE_ID --type Utf8 --maxsize 12 --value "CUSA99517"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" VERSION --type Utf8 --maxsize 8 --value "01.71"
(cd "$STAGE" && "$BIN/create-gp4" -out pkg.gp4 --content-id="IV0000-CUSA99517_00-WORLDOFPADMAN000" --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libc.prx sce_module/libSceFios2.prx" && "$BIN/PkgTool.Core" pkg_build pkg.gp4 "$BUILD_DIR")
mv -f "$BUILD_DIR/IV0000-CUSA99517_00-WORLDOFPADMAN000.pkg" "$BUILD_DIR/CUSA99517.pkg"
echo "Built $BUILD_DIR/CUSA99517.pkg"
