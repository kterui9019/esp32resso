#!/usr/bin/env bash
# Run on a full checkout in the release job, after downloading the tested binary.
set -euo pipefail
[[ "$GITHUB_REF" == refs/heads/main && "$GITHUB_SHA" == "$(git rev-parse HEAD)" ]] || exit 1

versions() {
  git tag --sort=-version:refname "$@" | awk '/^v[0-9]+\.[0-9]+\.[0-9]+$/'
}

# A rerun must not replace an existing binary or promote an older build.
published=$(versions --contains "$GITHUB_SHA")
if [[ -n "$published" ]]; then
  echo "This commit is already covered by ${published%%$'\n'*}."
  exit 0
fi

tags=$(versions --merged "$GITHUB_SHA")
last=${tags%%$'\n'*}
last=${last:-v4.0.0}
patch=${last##*.}
tag="${last%.*}.$((10#$patch + 1))"
if git show-ref --verify --quiet "refs/tags/$tag"; then
  echo "Refusing to reuse $tag from another branch." >&2
  exit 1
fi

bin="ECP3220J-DOT-$tag-0x0.bin"
cp scripts/wifi_public.h dist/wifi_local.h.txt
cd dist
mv firmware.bin "$bin"
sha256sum "$bin" wifi_local.h.txt > SHA256SUMS.txt

gh release create "$tag" "$bin" SHA256SUMS.txt wifi_local.h.txt \
  --repo "$GITHUB_REPOSITORY" --target "$GITHUB_SHA" \
  --title "DOT ${tag}（試作版）" --generate-notes --notes-file - <<EOF_NOTES
ESP32-S3-DevKitC-1 N8R2（8 MB）向け。実機での動作と電気的安全性は未検証です。
マシンの電源プラグを抜き、ESP32はUSB給電のみで確認してください。

- **$bin** を **0x0・全消去オフ** で書き込みます。NVSとOTA選択情報は初期化されます。同じ8 MB構成のSPIFFSは書き込み範囲外です。
- Wi-Fiの保存済み設定があれば引き継ぎます。未設定ならUSB-UART（115200 baud）で待機中に半角の \`?\` を送信し、表示された初期キーで \`espresso\` に接続してください。
- [書き込みと初期設定](https://github.com/$GITHUB_REPOSITORY/blob/$tag/README.md#書き込み) ・ [校正と補正](https://github.com/$GITHUB_REPOSITORY/blob/$tag/docs/pressure-v4.md)
EOF_NOTES
