#!/bin/bash
# Once: makes the key that signs updates of the game and puts it into the owner's password store (pass).
# Only the public half comes into the project. Nothing secret is printed or written to a disk outside the store.
set -euo pipefail
cd "$(dirname "$0")/.."
NAME=${UPDATE_KEY_NAME:-forestcity/update-key}
TAURI=${TAURI:-$HOME/Documents/Github/updates-sitetra-app/node_modules/.bin/tauri}
PUB=${UPDATE_PUB:-$PWD/scripts/update-key.pub}
STORE=${PASSWORD_STORE_DIR:-$HOME/.password-store}
[ -x "$TAURI" ] || { echo "The signing tool is missing: $TAURI"; exit 1; }
[ ! -e "$STORE/$NAME.gpg" ] || { echo "There is already a key in $NAME. It must stay: games out there trust only this one."; exit 1; }
umask 077
D=$(mktemp -d /dev/shm/update-key.XXXXXX)
trap 'shred -u "$D"/key* 2>/dev/null || true; rmdir "$D"' EXIT
"$TAURI" signer generate --ci -p "" -w "$D/key" > /dev/null
pass insert -m "$NAME" < "$D/key" > /dev/null
[ -s "$STORE/$NAME.gpg" ] || { echo "The password store did not take the key. Nothing was changed."; exit 1; }
umask 022
cat "$D/key.pub" > "$PUB"
echo "Done. The key is in your password store as $NAME."
if [ -n "$(pass git remote 2>/dev/null)" ]; then
  pass git push -q && echo "The store is backed up." || echo "Please back up the store: pass git push"
else
  echo "Your store has no copy elsewhere. If the key is lost, players have to download by hand once."
fi
