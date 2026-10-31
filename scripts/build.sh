#!/bin/sh -e


pio run -e release

#root="$(cd "$(dirname "$0")/.." && pwd)"
#for example in "$root"/examples/*/; do
#  pio run -d "$example" -e nano_esp32
#done