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
cp "$root/scripts/wifi_public.h" scripts/
printf 'test firmware\n' > dist/firmware.bin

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
publish
grep -qxF 'v4.0.1' args
grep -qxF "$(git rev-parse HEAD)" args
grep -qF 'ECP3220J-DOT-v4.0.1-0x0.bin' notes
(cd dist && sha256sum -c SHA256SUMS.txt)

git tag v4.0.1
rm args
publish
test ! -e args
git tag v4.0.9
git tag v4.0.10
git commit --allow-empty -qm next
printf 'next firmware\n' > dist/firmware.bin
publish
grep -qxF 'v4.0.11' args
echo "Release checks passed"
