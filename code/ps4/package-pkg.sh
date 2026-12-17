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
"$BIN/create-fself" -in="$ELF_FILE" -out="$BUILD_DIR/wop.oelf" --eboot "$STAGE/eboot.bin" --paid 0x3800000000000011 --authinfo 000000000000000000000000001C004000FF000000000080000000000000000000000000000000000000008000400040000000000000008000000000000000080040FFFF000000F000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
cp "$STAGE/eboot.bin" "$BUILD_DIR/eboot.bin"
cp "$TOOLCHAIN/samples/hello_world/sce_sys/about/right.sprx" "$STAGE/sce_sys/about/right.sprx"
cp "$ROOT/misc/ps5/icon0.png" "$STAGE/sce_sys/icon0.png"
python3 -c "from PIL import Image; Image.open('$ROOT/misc/ps5/launch-background-source.png').convert('RGBA').resize((1920,1080),Image.Resampling.LANCZOS).save('$STAGE/sce_sys/pic1.png'); Image.open('$ROOT/misc/ps5/background-source.png').convert('RGBA').resize((1000,560),Image.Resampling.LANCZOS).save('$STAGE/sce_sys/pic0.png')"
mkdir -p "$STAGE/fixes/shaderbin"
cp -f "$ROOT/wop-sources/ioQuake3-PS4/fixes/shaderbin/"*.bin "$STAGE/fixes/shaderbin/" 2>/dev/null || true
EXTRA_FILES=$(cd "$STAGE" && ls fixes/shaderbin/*.bin 2>/dev/null | tr "\n" " ")
SFO="$STAGE/sce_sys/param.sfo"
"$BIN/PkgTool.Core" sfo_new "$SFO"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" APP_TYPE --type Integer --maxsize 4 --value 1
"$BIN/PkgTool.Core" sfo_setentry "$SFO" APP_VER --type Utf8 --maxsize 8 --value "01.70"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" ATTRIBUTE --type Integer --maxsize 4 --value 0x00000042
"$BIN/PkgTool.Core" sfo_setentry "$SFO" ATTRIBUTE2 --type Integer --maxsize 4 --value 0x00000002
"$BIN/PkgTool.Core" sfo_setentry "$SFO" CATEGORY --type Utf8 --maxsize 4 --value "gde"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" CONTENT_ID --type Utf8 --maxsize 48 --value "IV0000-CUSA99517_00-WORLDOFPADMAN000"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
"$BIN/PkgTool.Core" sfo_setentry "$SFO" FORMAT --type Utf8 --maxsize 4 --value "obs"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" PARENTAL_LEVEL --type Integer --maxsize 4 --value 0
"$BIN/PkgTool.Core" sfo_setentry "$SFO" REMOTE_PLAY_KEY_ASSIGN --type Integer --maxsize 4 --value 1
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SERVICE_ID_ADDCONT_ADD_1 --type Utf8 --maxsize 20 --value ""
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SERVICE_ID_ADDCONT_ADD_2 --type Utf8 --maxsize 20 --value ""
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SERVICE_ID_ADDCONT_ADD_3 --type Utf8 --maxsize 20 --value ""
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SERVICE_ID_ADDCONT_ADD_4 --type Utf8 --maxsize 20 --value ""
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SERVICE_ID_ADDCONT_ADD_5 --type Utf8 --maxsize 20 --value ""
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SERVICE_ID_ADDCONT_ADD_6 --type Utf8 --maxsize 20 --value ""
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SERVICE_ID_ADDCONT_ADD_7 --type Utf8 --maxsize 20 --value ""
"$BIN/PkgTool.Core" sfo_setentry "$SFO" SYSTEM_VER --type Integer --maxsize 4 --value 0
"$BIN/PkgTool.Core" sfo_setentry "$SFO" TITLE --type Utf8 --maxsize 128 --value "World of Padman"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" TITLE_ID --type Utf8 --maxsize 12 --value "CUSA99517"
"$BIN/PkgTool.Core" sfo_setentry "$SFO" VERSION --type Utf8 --maxsize 8 --value "01.70"
(cd "$STAGE" && "$BIN/create-gp4" -out pkg.gp4 --content-id="IV0000-CUSA99517_00-WORLDOFPADMAN000" --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_sys/pic0.png sce_sys/pic1.png sce_module/libc.prx sce_module/libSceFios2.prx $EXTRA_FILES" && python3 -c "import xml.etree.ElementTree as ET; t=ET.parse('pkg.gp4'); r=t.getroot().find('rootdir'); d=ET.SubElement(r,'dir',{'targ_name':'fixes'}); ET.SubElement(d,'dir',{'targ_name':'shaderbin'}); t.write('pkg.gp4')" && "$BIN/PkgTool.Core" pkg_build pkg.gp4 "$BUILD_DIR")
mv -f "$BUILD_DIR/IV0000-CUSA99517_00-WORLDOFPADMAN000.pkg" "$BUILD_DIR/CUSA99517.pkg"
echo "Built $BUILD_DIR/CUSA99517.pkg"
