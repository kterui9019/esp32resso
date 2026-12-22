#!/usr/bin/env bash
# Exercise release selection without credentials, external requests or real tags.
set -euo pipefail
root=$PWD
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
cd "$temp"
git init -q -b main
git config user.name Test
git config user.email test@example.invalid
mkdir scripts dist
cp "$root"/scripts/{wifi_public.h,package_firmware.py} scripts/
images() {
  python3 -B - "$1" <<'PY'
from pathlib import Path
from scripts.package_firmware import ota_image
import hashlib
import sys

app = sys.argv[1].encode() * 100
Path("dist/firmware.bin").write_bytes(bytes(0x10000) + app)
payload = ota_image(app)
assert len(payload) == 52 + len(app)
assert payload[:16] == b"ECP3220J-DOT-OTA"
assert int.from_bytes(payload[16:20], "little") == len(app)
assert payload[20:52] == hashlib.sha256(app).digest()
assert payload[52:] == app
Path("dist/ota.bin").write_bytes(payload)
PY
}
images 'test firmware'

export GITHUB_REF=refs/heads/main GITHUB_REPOSITORY=example/test
gh() {
  printf '%s\n' "$@" > ../args
  cat > ../notes
}
export -f gh
publish() { GITHUB_SHA=$(git rev-parse HEAD) bash "$root/scripts/publish_firmware.sh"; }
git commit --allow-empty -qm initial
git tag v4.0.0
publish
test ! -e args

git commit --allow-empty -qm change
git tag v4.1.0-rc.1
if GITHUB_REF=refs/heads/topic publish; then exit 1; fi
test ! -e args
printf 'damaged' >> dist/ota.bin
if publish 2>/dev/null; then exit 1; fi
test ! -e args
images 'test firmware'
publish
grep -qxF 'v4.0.1' args
grep -qxF "$(git rev-parse HEAD)" args
for file in ECP3220J-DOT-v4.0.1-{0x0,OTA}.bin; do
  grep -qxF "$file" args
  grep -qF "$file" notes
  grep -qF "  $file" dist/SHA256SUMS.txt
done
(cd dist && sha256sum -c SHA256SUMS.txt)

git tag v4.0.1
rm args
publish
test ! -e args
git tag v4.0.9
git tag v4.0.10
git commit --allow-empty -qm next
images 'next firmware'
publish
grep -qxF 'v4.0.11' args
echo "Release checks passed"
