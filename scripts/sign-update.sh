#!/bin/bash
# sign-update.sh <version> <package ...>: writes <package>.sig beside each, with the key of update-key.sh. The secret never reaches the screen or a disk.
set -euo pipefail
NAME=${UPDATE_KEY_NAME:-forestcity/update-key}
TAURI=${TAURI:-$HOME/Documents/Github/updates-sitetra-app/node_modules/.bin/tauri}
V=$1; shift
TAURI_SIGNING_PRIVATE_KEY=$(pass show "$NAME")
export TAURI_SIGNING_PRIVATE_KEY TAURI_SIGNING_PRIVATE_KEY_PASSWORD=
for f in "$@"; do
  "$TAURI" signer sign --app-version "$V" "$f" > /dev/null
  [ -s "$f.sig" ]
  echo "signed $f"
done
