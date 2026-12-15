#!/bin/bash
# Publishes the version in CMakeLists.txt as a GitHub release of this repository, once.
# Usage: tools/release/publish.sh <folder with Friiz7-Installer.pkg and Friiz7-Demo.m4a>
# Needs GH_TOKEN with contents: write. Release notes: that version's section of CHANGELOG.md.
set -euo pipefail
ASSETS="$1"
REPO="${GITHUB_REPOSITORY:-bhojland-dev/friiz7}"

VERSION=$(grep -m1 -E '^project\(Friiz7 VERSION' CMakeLists.txt | sed -E 's/.*VERSION ([0-9.]+).*/\1/')
if [ -z "$VERSION" ]; then
  echo "::error::No version found in CMakeLists.txt"
  exit 1
fi
if gh release view "v$VERSION" --repo "$REPO" >/dev/null 2>&1; then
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
printf '\nDownload **Friiz7-Installer.pkg** below. Install guide: https://github.com/%s#how-to-install\n' "$REPO" >> "$NOTES"

gh release create "v$VERSION" "$ASSETS/Friiz7-Installer.pkg" "$ASSETS/Friiz7-Demo.m4a" \
  --repo "$REPO" --target "${GITHUB_SHA:-main}" \
  --title "Friiz7 $VERSION" --notes-file "$NOTES" --latest
echo "Published Friiz7 $VERSION"
