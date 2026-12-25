#!/usr/bin/env bash
# Builds and runs the ESP-NOW multi-device simulation (see README.md).
#   ./tests/device_sim/run.sh [--coverage] [test name filter]
set -euo pipefail

cd "$(dirname "$0")/../.."
SRC=tests/device_sim
OUT="${DEVICE_SIM_OUT:-/tmp/ventosync_device_sim}"
CXX="${CXX:-g++}"

FLAGS=(-std=c++20 -g -Wall -Wextra -D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined
       -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
if [ "${1:-}" = "--coverage" ]; then
  shift
  FLAGS=(-std=c++20 -g -O0 -Wall -Wextra --coverage -fkeep-inline-functions)
  OUT="${OUT}_coverage"
fi
rm -rf "$OUT"
mkdir -p "$OUT/tmp"

# Every ESPHome / ESP-IDF header the firmware includes resolves to the fakes,
# the project's own components to the real files.
grep -hoE '#include ["<](esp[^">]*|driver/[^">]*|freertos/[^">]*)[">]' \
    components/helpers/*.h components/ventilation_group/*.h | sed -E 's/#include ["<]//; s/[">]$//' | sort -u |
while read -r header; do
  case "$header" in
    esphome/components/ventilation_*) target="$PWD/${header#esphome/}" ;;
    *) target=fake_esphome.h ;;
  esac
  mkdir -p "$OUT/include/$(dirname "$header")"
  echo "#include \"$target\"" > "$OUT/include/$header"
done
INC=(-I"$OUT/include" -I"$SRC/fakes" -Icomponents/helpers -Icomponents/ventilation_group -Icomponents)

# -fno-gnu-unique: otherwise all loaded copies would share their inline globals.
"$CXX" "${FLAGS[@]}" "${INC[@]}" -fPIC -fvisibility=hidden -fno-gnu-unique -c "$SRC/device.cpp" -o "$OUT/device.o" &
for f in ventilation_logic/ventilation_logic ventilation_group/ventilation_state_machine; do
  "$CXX" "${FLAGS[@]}" -Icomponents -fPIC -fvisibility=hidden -fno-gnu-unique -c "components/$f.cpp" \
      -o "$OUT/$(basename "$f").o" &
done
"$CXX" "${FLAGS[@]}" -Icomponents -c "$SRC/espnow_tests.cpp" -o "$OUT/espnow_tests.o" &
for job in $(jobs -p); do wait "$job"; done

"$CXX" "${FLAGS[@]}" -shared -Wl,-Bsymbolic -o "$OUT/device.so" "$OUT/device.o" "$OUT/ventilation_logic.o" \
    "$OUT/ventilation_state_machine.o"
"$CXX" "${FLAGS[@]}" -o "$OUT/espnow_tests" "$OUT/espnow_tests.o" -ldl
"$OUT/espnow_tests" "$OUT/device.so" "$OUT/tmp" "$@"
