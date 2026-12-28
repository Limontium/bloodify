#!/bin/bash
# Builds out/bloodify-linux/: release binary, fonts, license notices, and optional icon/desktop files.
set -euo pipefail
cd "$(dirname "$0")/../.."
if [ -f env-linux.sh ]; then
  # shellcheck disable=SC1091
  source env-linux.sh
else
  export PATH="$HOME/.blood/bin:$PATH"
fi

new="out/.bloodify-linux"
out="out/bloodify-linux"
old="out/.bloodify-linux.old"
cleanup() {
  rm -rf "$new" "$old"
}
trap cleanup EXIT

rm -rf "$new" "$old"
mkdir -p "$new/fonts"

echo "Building bloodify.main (release)..."
blood build --release bloodify.main -o "$new/bloodify"

echo "Copying fonts..."
cp app/bloodify/fonts/*.ttf app/bloodify/fonts/*.txt "$new/fonts/"

echo "Building NOTICES.txt..."
{
  cat NOTICE
  for f in LICENSE librespot/NOTICE vorbis/NOTICE app/bloodify/NOTICE app/bloodify/fonts/*-OFL.txt licenses/*; do
    printf '\n\n======== %s ========\n\n' "$f"
    cat "$f"
  done
} > "$new/NOTICES.txt"

if [ -f packaging/bloodify.png ]; then
  cp packaging/bloodify.png "$new/bloodify.png"
else
  echo "warning: packaging/bloodify.png not found; omitting bloodify.png" >&2
fi

if [ -f packaging/bloodify.desktop ]; then
  cp packaging/bloodify.desktop "$new/bloodify.desktop"
else
  echo "warning: packaging/bloodify.desktop not found; omitting bloodify.desktop" >&2
fi

if [ -d "$out" ]; then
  mv "$out" "$old"
fi
mv "$new" "$out"
rm -rf "$old"

echo "$out  $(du -sh "$out" | cut -f1)"
