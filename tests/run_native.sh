#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${1:-$ROOT/build}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
CXX="${CXX:-g++}"
CC="${CC:-gcc}"
COMMON=(-O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer)
INCLUDES=(-I"$ROOT/headers" -I"$ROOT/tests/native/stubs" -I"$ROOT/lib/FlashPROM/src")
"$CXX" -std=c++17 "${COMMON[@]}" "${INCLUDES[@]}" "$ROOT/tests/native/settings_test.cpp" -o "$TMP/settings"
"$TMP/settings"
"$CXX" -std=c++17 "${COMMON[@]}" "${INCLUDES[@]}" "$ROOT/tests/native/flash_service_test.cpp" "$ROOT/lib/FlashPROM/src/FlashPROM.cpp" -o "$TMP/flash"
"$TMP/flash"
"$CXX" -std=c++17 "${COMMON[@]}" "${INCLUDES[@]}" -I"$ROOT/lib/NeoPico/src" "$ROOT/tests/native/neopico_test.cpp" "$ROOT/lib/NeoPico/src/NeoPico.cpp" -o "$TMP/neopico"
"$TMP/neopico"
# Compile the original encoder only into this host-side migration test.
for SRC in pb_common pb_encode; do
    "$CC" -std=c11 "${COMMON[@]}" -I"$ROOT/lib/nanopb" -c "$ROOT/lib/nanopb/$SRC.c" -o "$TMP/$SRC.o"
done
"$CC" -std=c11 "${COMMON[@]}" -I"$ROOT/lib/nanopb" -I"$BUILD/proto" -c "$BUILD/proto/config.pb.c" -o "$TMP/config.o"
"$CXX" -std=c++17 "${COMMON[@]}" -I"$ROOT/headers" -I"$ROOT/lib/nanopb" -I"$BUILD/proto" "$ROOT/tests/native/legacy_nanopb_test.cpp" "$TMP/pb_common.o" "$TMP/pb_encode.o" "$TMP/config.o" -o "$TMP/legacy"
"$TMP/legacy"
python3 -I - "$ROOT" "$TMP" <<'PY'
from pathlib import Path
import sys
root, tmp = map(Path, sys.argv[1:])
s = (root / 'src/drivers/switch2pro/Switch2ProDriver.cpp').read_text()
a = s.index('static void __not_in_flash_func(packStick)(')
b = s.index('\nstatic inline void packStickCached', a)
(tmp / 'stick_current.h').write_text(s[a:b].replace('__not_in_flash_func(packStick)', 'packStickCurrent'))
s = (root / 'src/addons/gamepad_usb_host_listener.cpp').read_text()
a = s.index('void GamepadUSBHostListener::unmount(')
b = s.index('\nvoid __not_in_flash_func', a)
(tmp / 'listener_unmount.h').write_text(s[a:b])
PY
"$CXX" -std=c++17 "${COMMON[@]}" -I"$TMP" "$ROOT/tests/native/disconnect_test.cpp" -o "$TMP/disconnect"
"$TMP/disconnect"
# Strict IEEE float evaluation: do not use fast-math or contraction here.
"$CXX" -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -Werror -I"$TMP" "$ROOT/tests/native/stick_test.cpp" -o "$TMP/sticks"
"$TMP/sticks"
SDK="${PICO_SDK_PATH:-/home/neur0ner/pico-sdk}"
MBEDTLS="${PICO_MBEDTLS_PATH:-$SDK/lib/mbedtls}"
"$CC" -std=c11 "${COMMON[@]}" -DMBEDTLS_CONFIG_FILE="\"$ROOT/headers/mbedtls_config.h\"" -I"$MBEDTLS/include" "$ROOT/tests/native/aes_test.c" "$MBEDTLS/library/aes.c" "$MBEDTLS/library/platform_util.c" -o "$TMP/aes"
"$TMP/aes"
