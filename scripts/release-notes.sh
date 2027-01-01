#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(cat VERSION)
tag=${1:-}
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ && $tag == "v$version" ]] || {
    echo 'Release tag must match VERSION.' >&2
    exit 1
}
test "$(git rev-parse "refs/tags/$tag^{commit}")" = "$(git rev-parse HEAD)"
awk -v heading="# Yummysic $version" '
    $0 == heading { notes = 1 }
    notes && /^# / && $0 != heading { exit }
    notes { print }
    END { if (!notes) exit 1 }
' CHANGELOG.md
