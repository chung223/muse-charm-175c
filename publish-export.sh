#!/bin/bash
# 把要公開的內容，從這個工作資料夾複製到公開 repo 的本機副本（預設 /Volumes/Dev/muse-charm-175c）。
# 只複製列在下面的東西：原始碼、腳本、說明、預覽圖。
# 不會複製：編好的韌體（openai-live-work/、build-*、備份的 .bin）、個人頭像素材（avatar-clips/）、任何金鑰。
# 複製完只會顯示差異，不會自己 commit 或 push。
set -euo pipefail
root=/Volumes/Dev/muse
dest=${1:-/Volumes/Dev/muse-charm-175c}
[ -d "$dest/.git" ] || { echo "$dest 不是 git 資料夾" >&2; exit 1; }
cd "$root"
# 最上層：腳本、說明、設定
for f in README.md LICENSE .gitignore *.sh *.py qemu-dual-boot.sdkconfig qemu-dual-boot-result-*.txt; do
    [ -f "$f" ] && cp -p "$f" "$dest/"
done
rsync -a --delete preview/ "$dest/preview/"
rsync -a --delete --exclude obj --exclude out --exclude oai_view openai-view-sim/ "$dest/openai-view-sim/"
# 兩份上游程式（含我們的修改）：只拿 git 認得、沒被忽略的檔案，所以編譯產物不會跟過去
for sub in muse-gadget-sdk openai-live-esp32; do
    mkdir -p "$dest/$sub"
    git -C "$sub" ls-files -co --exclude-standard -z > "$dest/.export-list"
    rsync -a --delete --delete-excluded --from0 --files-from="$dest/.export-list" "$sub/" "$dest/$sub/"
    rm -f "$dest/.export-list"
    git -C "$sub" rev-parse HEAD > "$dest/$sub/UPSTREAM_COMMIT"
done
git -C "$dest" add -A
git -C "$dest" status --short | head -40
echo "共 $(git -C "$dest" status --short | wc -l | tr -d ' ') 個檔案有變動；還沒 commit。"
