# Packages, releases and updates

| Script | Does |
|---|---|
| `package-linux.sh`, `package-mac.sh`, `package-windows.sh` | the packages for players; `GAME=0.2` before it names the version |
| `build-flags.sh` | version and public update key for the compiler. No `GAME`: a "dev" build, which never looks for updates |
| `update-key.sh` | once: makes the key that signs updates, into the owner's password store. Done on 2026-12-24 |
| `sign-update.sh` | signs packages with it (used by the next one) |
| `publish-update.sh` | offers a published release to the games out there |

## A new version

1. Tag and push: `git tag v0.2 && git push origin v0.2`. GitHub builds the three packages and publishes them (`.github/workflows/release.yml`).
2. Try them. So far nobody is offered anything.
3. `bash scripts/publish-update.sh 0.2` loads the packages, compares them with `SHA256SUMS.txt`, signs them (the password store asks for its key) and writes `updates/stable.json`.
4. Commit that file to `main` and push. Within about five minutes every game that starts sees the new version at its title and asks the player.

To take a bad version back: `git revert` that commit and push. Who has it already keeps it until a higher version comes; a game never goes to a lower one. A version that twice does not reach its title goes back to the old one by itself.

Versions are numbers with dots, `0.2` or `0.2.1`, each higher than the last. The package names must stay as they are: the game accepts no others.

## How the game does it

`src/update.h`, whose first lines explain the folder `.update`. The address of the feed is `Update::FEED`, and hosts it may load from are in `Fetch::allowed`: both change when updates.sitetra.com takes over. The answer of that service (one `url` and `signature` instead of `platforms`) is understood already, its other file names are not.

## Trying it out

`tools/update_test.py` with two builds of `tools/update_test.cpp`: good and bad updates, a kill at every step, tricks in the package. A full game can be pointed at a feed on the same computer with `GRIDLOCK_UPDATES=http://127.0.0.1:<port>/stable.json`; signatures count there, too. Other public key for such a build: `UPDATE_PUB=<file>`.
