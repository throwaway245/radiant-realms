#!/usr/bin/env bash
# Keep the bundled art and the sprite loader in sync:
#
#   * every path handed to loadArt() must exist under app/assets
#   * every bundled PNG must be referenced, so duplicate or dead files show up
#
# Run from anywhere: app/tools/check_assets.sh
set -uo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"   # app/
code=("$here/src" "$here/include")
status=0

referenced() {
  grep -rho 'loadArt("[^"]*"' "${code[@]}" | sed 's/loadArt("//; s/"$//' | sort -u
}

while IFS= read -r path; do
  if [ ! -f "$here/assets/$path" ]; then
    echo "missing sprite: assets/$path" >&2
    status=1
  fi
done < <(referenced)

while IFS= read -r file; do
  if ! grep -rq "\"$file\"" "${code[@]}"; then
    echo "unreferenced sprite: assets/$file" >&2
    status=1
  fi
done < <(cd "$here/assets" && find . -name '*.png' | sed 's|^\./||' | sort)

if [ "$status" -eq 0 ]; then
  echo "art manifest OK: $(referenced | wc -l) sprite loads resolve inside app/assets"
else
  echo "art manifest is out of sync with app/assets" >&2
fi
exit "$status"
