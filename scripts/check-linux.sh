#!/bin/bash
# CI-style Linux verification script for Bloodify workspace packages and release build.
set -uo pipefail
cd "$(dirname "$0")/.."
if [ -f env-linux.sh ]; then
  # shellcheck disable=SC1091
  source env-linux.sh
else
  export PATH="$HOME/.blood/bin:$PATH"
fi

skip_build=0
for arg in "$@"; do
  case "$arg" in
    --skip-build) skip_build=1 ;;
    -h|--help)
      echo "Usage: $0 [--skip-build]"
      exit 0
      ;;
    *)
      echo "error: unknown option: $arg" >&2
      echo "Usage: $0 [--skip-build]" >&2
      exit 2
      ;;
  esac
done

declare -a labels=()
declare -a statuses=()
failures=0

run_step() {
  local label="$1"
  shift
  echo
  echo "==> $label"
  echo "    cmd: $*"
  if "$@"; then
    labels+=("$label")
    statuses+=("PASS")
  else
    local rc=$?
    labels+=("$label")
    statuses+=("FAIL (exit $rc)")
    failures=$((failures + 1))
  fi
}

skip_step() {
  local label="$1"
  local reason="$2"
  echo
  echo "==> $label"
  echo "    SKIP: $reason"
  labels+=("$label")
  statuses+=("SKIP ($reason)")
}

# Fresh clones have no accepted head yet; --frozen refuses without one.
run_step "blood check (accept head)" blood check

run_step "test vorbis" blood test --frozen vorbis
run_step "test visuals" blood test --frozen visuals
run_step "test librespot" blood test --frozen librespot

if ! command -v ffmpeg >/dev/null 2>&1; then
  echo
  echo "note: ffmpeg is not installed; sound/files/files_tests.blood may fail if it shells out to ffmpeg."
fi
run_step "test sound" blood test --frozen sound

run_step "test soloist" blood test --frozen soloist

if [ -f visuals/linux/package.blood ]; then
  run_step "test visuals.linux" blood test --frozen visuals.linux
else
  skip_step "test visuals.linux" "visuals/linux/package.blood not present"
fi

if [ "$skip_build" -eq 1 ]; then
  skip_step "build app/bloodify/build-linux.sh" "--skip-build passed"
else
  run_step "build app/bloodify/build-linux.sh" app/bloodify/build-linux.sh
fi

echo
echo "==================== Linux Check Summary ===================="
for i in "${!labels[@]}"; do
  printf "  %-36s %s\n" "${labels[$i]}" "${statuses[$i]}"
done
echo "============================================================="

if [ "$failures" -ne 0 ]; then
  echo "Result: $failures step(s) failed."
  exit 1
fi
echo "Result: all executed steps passed."
