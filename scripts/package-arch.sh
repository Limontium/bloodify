#!/usr/bin/env bash
# Package an existing Linux archive with the native Arch tooling.
set -euo pipefail
version=$1
archive=$2
root=$(cd "$(dirname "$0")/.." && pwd)
archive=$(realpath "$archive")
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
[[ $(basename "$archive") == "yummysic-$version-x86_64.tar.gz" ]]
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cp "$archive" "$work/"
cd "$work"
sum=$(sha256sum "$(basename "$archive")" | cut -d' ' -f1)
sed -e "s/@VERSION@/$version/g" -e "s/@SHA256@/$sum/g" "$root/packaging/arch/PKGBUILD.in" >PKGBUILD
export PKGDEST="$work"
makepkg --nodeps
pkg=$(makepkg --packagelist)
[[ -f $pkg && $pkg == *.pkg.tar.zst ]]
bsdtar -xOf "$pkg" usr/lib/yummysic/yummysic | cmp - src/yummysic/yummysic
bsdtar -xOf "$pkg" usr/lib/yummysic/BUILD | cmp - src/yummysic/BUILD
bsdtar -tf "$pkg" > entries
for f in usr/share/licenses/yummysic-omarchy/{NOTICES.txt,LICENSE.wgpu} usr/bin/yummysic; do
    grep -Fxq "$f" entries
done
cp "$pkg" "$(dirname "$archive")/"
