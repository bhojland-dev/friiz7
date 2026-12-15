#!/bin/bash
# Updates the public download page github.com/bhojland-dev/friiz7-download from main:
#  1. copies download-page/ (README, pictures) to the download repository's main branch;
#  2. the first time a version number (project(Friiz7 VERSION x.y.z) in CMakeLists.txt) reaches
#     main, publishes it there as a release with the installer and the demo. Notes: CHANGELOG.md.
# Usage: tools/release/publish.sh <folder with Friiz7-Installer.pkg, Friiz7-Demo.m4a and Friiz7-Cartridges.m4a>
# Needs GH_TOKEN: a token with Contents read/write on the download repository.
set -euo pipefail
ASSETS=$(cd "$1" && pwd)
SRC=$(pwd)
PAGE_REPO="${PAGE_REPO:-bhojland-dev/friiz7-download}"
PAGE_URL="${PAGE_URL:-https://x-access-token:${GH_TOKEN}@github.com/${PAGE_REPO}.git}"

# 1. Page content. Works on an empty repository too (the first push creates main).
WORK=$(mktemp -d)
git clone -q "$PAGE_URL" "$WORK/page" 2>/dev/null || git clone "$PAGE_URL" "$WORK/page"
cd "$WORK/page"
if git rev-parse -q --verify origin/main >/dev/null; then
  git checkout -q -B main origin/main
else
  git symbolic-ref HEAD refs/heads/main
fi
cp -R "$SRC/download-page/." .
git add -A
if git diff --cached --quiet; then
  echo "Download page text is up to date"
else
  git -c user.name="github-actions[bot]" -c user.email="41898282+github-actions[bot]@users.noreply.github.com" \
    commit -q -m "Update download page from friiz7"
  git push -q origin main
  echo "Download page text updated"
fi
cd "$SRC"

# 2. Release, once per version.
VERSION=$(grep -m1 -E '^project\(Friiz7 VERSION' CMakeLists.txt | sed -E 's/.*VERSION ([0-9.]+).*/\1/')
if [ -z "$VERSION" ]; then
  echo "::error::No version found in CMakeLists.txt"
  exit 1
fi
if gh release view "v$VERSION" --repo "$PAGE_REPO" >/dev/null 2>&1; then
  echo "Friiz7 $VERSION is already on the download page"
  exit 0
fi

# This version's section of CHANGELOG.md, without its heading.
NOTES=$(mktemp)
awk -v v="$VERSION" '/^## / { on = ($2 == v); next } on' CHANGELOG.md > "$NOTES"
if ! grep -q '[^[:space:]]' "$NOTES"; then
  echo "::error::CHANGELOG.md has no section for $VERSION"
  exit 1
fi
printf '\nDownload **Friiz7-Installer.pkg** below. Install guide: https://github.com/%s#how-to-install\n' "$PAGE_REPO" >> "$NOTES"

gh release create "v$VERSION" "$ASSETS/Friiz7-Installer.pkg" "$ASSETS/Friiz7-Demo.m4a" "$ASSETS/Friiz7-Cartridges.m4a" \
  --repo "$PAGE_REPO" --target main \
  --title "Friiz7 $VERSION" --notes-file "$NOTES" --latest
echo "Published Friiz7 $VERSION on https://github.com/$PAGE_REPO"
