#!/bin/bash
# Use the runner's temporary directory to test a Finder-style copy without launching the host.
set -euo pipefail
image=${1:?Expected a disk image}
work=$(mktemp -d "${RUNNER_TEMP:-${TMPDIR:-/tmp}}/shimano-check.XXXXXXXX")
name="TailScale RDP Shimano.app"
copy="$work/$name"
mkdir "$work/volume"
hdiutil verify "$image"
hdiutil attach -readonly -nobrowse -mountpoint "$work/volume" "$image"
trap 'hdiutil detach "$work/volume"' EXIT
test "$(readlink "$work/volume/Applications")" = /Applications
test -d "$work/volume/$name"
test ! -L "$work/volume/$name"
ditto "$work/volume/$name" "$copy"
hdiutil detach "$work/volume"
trap - EXIT

test "$(plutil -extract CFBundleIdentifier raw "$copy/Contents/Info.plist")" = io.github.ewatylerdurden.shimano
test -x "$copy/Contents/MacOS/TailRemote"
lipo "$copy/Contents/MacOS/TailRemote" -verify_arch arm64
test -s "$copy/Contents/Resources/Web/index.html"
codesign --verify --deep --strict "$copy"
if [[ -n ${2:-} ]]; then
    cmp "$2/Contents/MacOS/TailRemote" "$copy/Contents/MacOS/TailRemote"
    cmp "$2/Contents/Resources/Web/index.html" "$copy/Contents/Resources/Web/index.html"
fi
