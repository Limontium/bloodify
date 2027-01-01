#!/usr/bin/env bash
# Build from the checkout, then package the same tree for both formats.
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(cat VERSION)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ && $(uname -m) == x86_64 ]]
[[ ${1:-} == "" || $1 == --arch ]] || { echo "Usage: $0 [--arch]" >&2; exit 2; }
lib=${WGPU_LIB:-/usr/local/lib/libwgpu_native.so}
# Linux x86_64 libwgpu_native.so from the v29.0.1.1 release used in linux.yml.
echo "be0d8270dd9d78e1039eeb413ee21be8a89776a752e56d6b0f57eefbbc2d749c  $lib" | sha256sum -c -
sha=$(git rev-parse HEAD)
[[ $(git show HEAD:VERSION) == "$version" ]]
git diff --quiet HEAD -- || { echo 'Commit tracked changes before packaging.' >&2; exit 1; }
app/bloodify/build-linux.sh
mkdir -p out/release
work=$(mktemp -d "$PWD/out/package.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
cp -a out/yummysic-linux "$work/yummysic"
install -m755 packaging/start "$work/yummysic/start"
install -m755 "$lib" "$work/yummysic/libwgpu_native.so"
install -m644 licenses/wgpu-native-MIT.txt "$work/yummysic/LICENSE.wgpu"
printf '%s\n%s\n' "$version" "$sha" > "$work/yummysic/BUILD"
dest="$PWD/out/release"
cd "$work"
archive="yummysic-$version-x86_64.tar.gz"
tar --sort=name --owner=0 --group=0 --numeric-owner -czf "$archive" yummysic
files=("$archive")
if [[ ${1:-} == --arch ]]; then
    sum=$(sha256sum "$archive" | cut -d' ' -f1)
    sed -e "s/@VERSION@/$version/g" -e "s/@SHA256@/$sum/g" ../../packaging/arch/PKGBUILD.in >PKGBUILD
    makepkg
    pkg="yummysic-omarchy-$version-5-x86_64.pkg.tar.zst"
    bsdtar -xOf "$pkg" usr/lib/yummysic/yummysic | cmp - yummysic/yummysic
    files+=("$pkg")
fi
sha256sum "${files[@]}" > SHA256SUMS
sha256sum -c SHA256SUMS
cp "${files[@]}" SHA256SUMS "$dest/"
