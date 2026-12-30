#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source env-linux.sh
mkdir -p out
blood build librespot.spot.main -o out/spot
