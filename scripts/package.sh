#!/bin/bash
# Create an installable archive with the packaged payload.
set -euo pipefail
cd "$(dirname "$0")/.."
test -f payload/VegaUVDAbiFix.kext/Contents/MacOS/VegaUVDAbiFix
mkdir -p dist
archive="$PWD/dist/VegaUVDAbiFix-0.2.3-alpha.1.zip"
rm -f "$archive"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/scripts" "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/payload"
cp -R payload/VegaUVDAbiFix.kext "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/payload/"
cp scripts/efi.py scripts/build.sh scripts/package.sh scripts/verify_recovery.py scripts/verify_vce_guard.py scripts/capture_vce_boot.py scripts/trace_vce_boot.d scripts/trace_vce_start.d "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/scripts/"
cp install.sh uninstall.sh status.sh LICENSE NOTICE.md README.md RELEASE_NOTES.md "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/"
cp -R CPUFriend CPUFriend.xcodeproj docs "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/"
mkdir -p "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/tests"
cp tests/test_efi.py tests/vt_decode.swift tests/test_uvd_recovery.cpp tests/test_vce_gate.cpp "$tmp/VegaUVDAbiFix-0.2.3-alpha.1/tests/"
cd "$tmp"
zip -qr -X "$archive" VegaUVDAbiFix-0.2.3-alpha.1
echo "$archive"
