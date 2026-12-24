#!/usr/bin/env bash
# Run on a full checkout after downloading both tested images.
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
ota="ECP3220J-DOT-$tag-OTA.bin"
python3 scripts/package_firmware.py --verify-pair
cp scripts/wifi_public.h dist/wifi_local.h.txt
cd dist
mv firmware.bin "$bin"
mv ota.bin "$ota"
sha256sum "$bin" "$ota" wifi_local.h.txt > SHA256SUMS.txt

gh release create "$tag" "$bin" "$ota" SHA256SUMS.txt wifi_local.h.txt \
  --repo "$GITHUB_REPOSITORY" --target "$GITHUB_SHA" \
  --title "DOT ${tag}（試作版）" --generate-notes --notes-file - <<EOF_NOTES
ESP32-S3-DevKitC-1 N8R2（8 MB）向け。実機での動作と電気的安全性は未検証です。
マシンの電源プラグを抜き、ESP32はUSB給電のみで確認してください。

**旧レシピ形式（v4.0.5以前）からの初回更新でプロファイルが初期4件に戻ります。** 残したいレシピは先に控えてください。保存済みの校正値は全レシピの圧力に適用されます。

- **通常のレシピと手動抽出では14 bar到達を記録し、その値だけでは停止しません。** 機械的な過圧保護が必要です。校正用測定の圧力停止は維持しています。Z-C異常の詳細はショット履歴で確認できます。
- 抽出画面で粉量を入力すると、レシオに応じた目標重量を表示します。レシオと固定重量では、カップを載せてDOTを風袋引きしてください。予熱には終了条件「時間」を選べます。
- **初回・復旧用 USB**　**$bin** を **0x0・全消去オフ** で書き込みます。NVSとOTA選択情報は初期化されます。同じ8 MB構成のSPIFFSは書き込み範囲外です。
- **スマホからの更新用 OTA**　OTA対応版を導入済みの場合は **$ota** をダウンロードし、本体の設定画面で選択します。USB書き込みには使えません。
- OTAファイルに含まれるSHA-256は破損の検出用です。署名による発行元の確認は行いません。信頼できるネットワークと配布元を使用してください。
- Wi-Fiの保存済み設定があれば引き継ぎます。未設定ならUSB-UART（115200 baud）で待機中に半角の \`?\` を送信し、表示された初期キーで \`espresso\` に接続してください。
- [書き込みと初期設定](https://github.com/$GITHUB_REPOSITORY/blob/$tag/README.md#書き込み) ・ [校正と補正](https://github.com/$GITHUB_REPOSITORY/blob/$tag/docs/pressure-v4.md)
EOF_NOTES
