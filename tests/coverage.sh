#!/usr/bin/env bash
# Coverage of all native tests (unit tests + device simulation) as one report; fails below 90 % of the lines.
# Needs gcovr (pip install gcovr). Extra arguments go to gcovr, e.g. --html-details out.html
#   ./tests/coverage.sh
# The YAML lambdas are not compiled by any native test and therefore do not appear in the report;
# the script of dashboard.html has its own report and threshold in tests/dashboard/page.test.mjs.
set -euo pipefail

cd "$(dirname "$0")/.."
export DEVICE_SIM_OUT="${DEVICE_SIM_OUT:-/tmp/ventosync_device_sim}"
OUT=/tmp/ventosync_unit_coverage
rm -rf "$OUT"
mkdir -p "$OUT"

for f in tests/simple_test_runner components/ventilation_logic/ventilation_logic \
         components/ventilation_group/ventilation_state_machine; do
  "${CXX:-g++}" -std=c++17 -g -O0 --coverage -fkeep-inline-functions -Icomponents -c "$f.cpp" -o "$OUT/$(basename "$f").o" &
done
for job in $(jobs -p); do wait "$job"; done
"${CXX:-g++}" --coverage -o "$OUT/unit_tests" "$OUT"/*.o
"$OUT/unit_tests" > "$OUT/log.txt" || { tail -20 "$OUT/log.txt"; exit 1; }
tests/device_sim/run.sh --coverage

for part in "$OUT" "${DEVICE_SIM_OUT}_coverage"; do
  gcovr -r . --object-directory "$part" "$part" --filter components/ --exclude-throw-branches \
        --merge-mode-functions=separate --json "$part/coverage.json"
done
gcovr -r . -a "$OUT/coverage.json" -a "${DEVICE_SIM_OUT}_coverage/coverage.json" \
      --merge-mode-functions=separate --print-summary --fail-under-line 90 "$@"
