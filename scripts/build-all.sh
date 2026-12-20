#!/bin/sh

PIO="${PIO:-pio}"
root="$(cd "$(dirname "$0")/.." && pwd)"
failed=""
passed=""

envsOf() {
  sed -n 's/^\[env:\([^]]*\)\].*/\1/p' "$1/platformio.ini"
}

buildEnvs() {
  dir="$1"
  label="$2"
  for env in $(envsOf "$dir"); do
    echo "==> Building $label [$env]"
    if "$PIO" run -d "$dir" -e "$env"; then
      passed="$passed\n  $label [$env]"
    else
      failed="$failed\n  $label [$env]"
    fi
  done
}

buildEnvs "$root" "root"
for example in "$root"/examples/*/; do
  [ -f "$example/platformio.ini" ] || continue
  buildEnvs "${example%/}" "examples/$(basename "$example")"
done

echo
echo "Passed:"
printf "$passed\n"
if [ -n "$failed" ]; then
  echo "Failed:"
  printf "$failed\n"
  exit 1
fi
