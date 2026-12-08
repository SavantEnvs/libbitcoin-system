#!/usr/bin/env bash
#
# mayhem/test.sh — run libbitcoin-system's own unit test suite (built by mayhem/build.sh with
# the project's normal flags) and report CTRF counts parsed from the runner's summary.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

runner="$SRC/build/tests/libbitcoin-system-test"
if [ ! -x "$runner" ]; then
  echo "test runner $runner missing — mayhem/build.sh should have built it" >&2
  emit_ctrf "libbitcoin-unit-test" 0 1 0
  exit 1
fi

# The test suite reads/writes scratch files relative to the cwd.
work=$(mktemp -d "${TMPDIR:-/tmp}/lbs-test.XXXXXX")
log="$work/report.txt"
( cd "$work" && "$runner" --run_test='*' --report_level=short --log_level=error ) > "$log" 2>&1
rc=$?
tail -n 20 "$log"

# Top-level summary from the runner: "  N test cases out of M passed" / "  K test cases out of M failed".
total=$(grep -m1 -E '^  [0-9]+ test cases? out of [0-9]+ passed' "$log" | awk '{print $6}')
passed=$(grep -m1 -E '^  [0-9]+ test cases? out of [0-9]+ passed' "$log" | awk '{print $1}')
failed=$(grep -m1 -E '^  [0-9]+ test cases? out of [0-9]+ failed' "$log" | awk '{print $1}')
rm -rf "$work"

if [ -z "${total:-}" ] || [ -z "${passed:-}" ] || [ "$total" -eq 0 ]; then
  echo "could not parse a test summary from the runner (rc=$rc)" >&2
  emit_ctrf "libbitcoin-unit-test" 0 1 0
  exit 1
fi
failed=${failed:-0}
other=$(( total - passed - failed ))
[ "$rc" -eq 0 ] || [ "$failed" -gt 0 ] || failed=1
emit_ctrf "libbitcoin-unit-test" "$passed" "$failed" 0 0 "$other"
