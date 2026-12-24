#!/bin/bash
# publish-update.sh <version>: offers a published release to the games out there. Loads its three packages, compares, signs, and writes updates/stable.json,
# which takes effect once it is on main. See scripts/README.md.
set -euo pipefail
cd "$(dirname "$0")/.."
V=${1:?which version, for example 0.2}
[[ "$V" =~ ^[0-9]{1,6}(\.[0-9]{1,6}){1,3}$ ]] || { echo "Not a version: $V"; exit 1; }
FROM=${UPDATE_FROM:-https://github.com/MarcGodard/forestcity-519/releases/download/v$V}
PUB=${UPDATE_PUB:-$PWD/scripts/update-key.pub}
FEED=${UPDATE_FEED:-$PWD/updates/stable.json}
[ -s "$PUB" ] || { echo "There is no public key yet: scripts/update-key.sh makes it"; exit 1; }
FILES=(Forest-City-Windows.zip Forest-City-Mac.zip Forest-City-Linux.tar.gz)
D=$PWD/build/update-$V; mkdir -p "$D"
for f in SHA256SUMS.txt "${FILES[@]}"; do curl -fL --retry 3 -sS -o "$D/$f" "$FROM/$f"; done
for f in "${FILES[@]}"; do (cd "$D" && awk -v f="$f" '$2 == f || $2 == "*" f' SHA256SUMS.txt | sha256sum -c --strict -); done
bash "$PWD/scripts/sign-update.sh" "$V" "${FILES[@]/#/$D/}"
node - "$V" "$FROM" "$PUB" "$FEED" "$D" <<'JS'
// Checks each signature as the game does, then writes the feed.
const [V, from, pub, feed, dir] = process.argv.slice(2), fs = require('fs'), c = require('crypto')
const lines = (f) => Buffer.from(fs.readFileSync(f, 'utf8').trim(), 'base64').toString().split('\n')
const key = Buffer.from(lines(pub)[1], 'base64')
const spki = c.createPublicKey({ key: Buffer.concat([Buffer.from('302a300506032b6570032100', 'hex'), key.subarray(10)]), format: 'der', type: 'spki' })
const platforms = {}
for (const [os, f] of Object.entries({ windows: 'Forest-City-Windows.zip', mac: 'Forest-City-Mac.zip', linux: 'Forest-City-Linux.tar.gz' })) {
  const s = lines(`${dir}/${f}.sig`), sig = Buffer.from(s[1], 'base64'), said = s[2].slice('trusted comment: '.length)
  const hash = c.createHash('blake2b512').update(fs.readFileSync(`${dir}/${f}`)).digest()
  const fields = said.split('\t')
  if (!key.subarray(2, 10).equals(sig.subarray(2, 10)) || !c.verify(null, hash, spki, sig.subarray(10)) ||
      !c.verify(null, Buffer.concat([sig.subarray(10), Buffer.from(said)]), spki, Buffer.from(s[3], 'base64')) ||
      !fields.includes('file:' + f) || !fields.includes('version:' + V)) {
    console.error(`${f}: the signature does not fit scripts/update-key.pub. Nothing was written.`)
    process.exit(1)
  }
  platforms[os] = { url: `${from}/${f}`, signature: fs.readFileSync(`${dir}/${f}.sig`, 'utf8').trim() }
}
fs.mkdirSync(require('path').dirname(feed), { recursive: true })
fs.writeFileSync(feed, JSON.stringify({ version: V, pub_date: new Date().toISOString(), platforms }, null, 2) + '\n')
JS
echo "Written: $FEED. It counts from the moment it is on main:"
echo "  git add updates/stable.json && git commit -m 'Offer version $V' && git push origin HEAD:main"
