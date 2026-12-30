# Packages, releases and updates

| Script | Does |
|---|---|
| `build-radio.sh windows\|linux\|mac`, `radio-licence.sh` | the small ffmpeg that receives the real stations, and the text that goes beside it. The packages build it when it is not there |
| `package-linux.sh`, `package-mac.sh`, `package-windows.sh` | the packages for players; `GAME=0.2` before it names the version |
| `dmg.py`, `dmg-tools.txt` | the window of the disk image, and what makes it, nailed down by checksum |
| `build-flags.sh` | version and public update key for the compiler. No `GAME`: a "dev" build, which never looks for updates |
| `symbols.sh` | what turns the addresses in a crash report into names, called by the package scripts |
| `update-key.sh` | once: makes the key that signs updates, into the owner's password store. Done on 2026-12-24 |
| `sign-update.sh` | signs packages with it (used by the next one) |
| `publish-update.sh` | offers a published release to the games out there |

## A new version

1. Tag and push: `git tag v0.2 && git push origin v0.2`. GitHub builds the packages and publishes them (`.github/workflows/release.yml`).
2. Try them. So far nobody is offered anything.
3. `bash scripts/publish-update.sh 0.2` loads the two zips and the tar.gz, compares them with `SHA256SUMS.txt`, signs them (the password store asks for its key) and writes `updates/stable.json`.
4. Commit that file to `main` and push. Within about five minutes every game that starts sees the new version at its title and asks the player.
5. Website, same day: the checksums of `Forest-City-Setup.exe`, `Forest-City.dmg` and `Forest-City-Linux.tar.gz` on the downloads page, copied from the `SHA256SUMS.txt` of this release, with a link to `releases/latest/download/SHA256SUMS.txt` and how to compare them. Load each file once and compare it with what the page says.

To take a bad version back: `git revert` that commit and push. Who has it already keeps it until a higher version comes; a game never goes to a lower one. A version that twice does not reach its title goes back to the old one by itself.

Versions are numbers with dots, `0.2` or `0.2.1`, each higher than the last. The package names must stay as they are: the game accepts no others, and the website links to `releases/latest/download/<name>`.

## Where a download comes from

From the first release after 0.5 on, GitHub signs a statement for every file: built by `release.yml` in this repository from this tag. Anybody can check it with GitHub's command line tool, and compare the file with `SHA256SUMS.txt`:

```bash
gh attestation verify Forest-City-Setup.exe --repo MarcGodard/forestcity-519
```

That says who built it. It is not the signature Windows asks for, SmartScreen still warns.

## What a release holds

| File | For |
|---|---|
| `Forest-City-Setup.exe` | Windows, from `windows/setup.nsi` with NSIS (zlib licence, free for any use; Fedora's package `mingw32-nsis`). Into `%LOCALAPPDATA%\Programs\Forest City`, no admin rights, so the updater can write there. Saves are in `%LOCALAPPDATA%\Forest City` and stay |
| `Forest-City.dmg` | Mac, with a link to Applications and the steps for an unsigned app behind the icons (`tools/setup_art.py`) |
| `Forest-City-Linux.tar.gz` | Linux, people and updater |
| `Forest-City-Windows.zip`, `Forest-City-Mac.zip` | the updater, and who wants no setup. A game that was put in by the setup or the disk image updates from these, too |

Everything in the setup's folder is ours: the uninstaller empties it, whatever updates have added. After an update the game corrects the version shown under Apps.

A Mac starts a new app from Downloads, or one inside the disk image, from a place that cannot be written to. The title then asks the player to move it into Applications (`Update::misplaced`).

Apple's own words for the steps in `read-me-mac.txt`: [macOS 15 and newer](https://support.apple.com/guide/mac-help/open-a-mac-app-from-an-unknown-developer-mh40616/mac), [macOS 14](https://support.apple.com/guide/mac-help/open-a-mac-app-from-an-unidentified-developer-mh40616/14.0/mac/14.0). Look again when a new macOS comes.

## How the game does it

`src/update.h`, whose first lines explain the folder `.update`. The address of the feed is `Update::FEED`, and hosts it may load from are in `Fetch::allowed`: both change when updates.sitetra.com takes over. The answer of that service (one `url` and `signature` instead of `platforms`) is understood already, its other file names are not.

## Future city pack hosting

Proposed for later. Use the existing public file storage on forestcity519.ca. Keep installers and signed game updates on GitHub. Players should still be able to start in London offline.

1. Bundle `london-on.city` and its matching `london-on.bus` in one reproducible ZIP. The bus file depends on the map's road network. Include the required map credits and data terms.
2. Reuse an existing archive when its SHA-256 matches. Otherwise upload a new public file with a digest in its name. Keep old versions for previous releases. Sitetra's regular uploader supports ZIPs. Its MCP upload tickets currently exclude ZIPs, so verify a supported upload path before automating publication.
3. Download the published file and verify it. Commit its public URL, byte count, full SHA-256 and city format in `assets.lock.json`. Reverting the lock file selects the previous pair.
4. Have local builds and GitHub Actions cache by digest, verify before extracting and stop on a mismatch. Preserve experimental local bakes. Test a clean checkout, a cached build and rollback.
5. Verify Linux, macOS and Windows packages include the matching pair and run offline with buses. Only then stop tracking the two generated files and update the build instructions and repository rules.

## Crash reports

A game that breaks writes a few lines and sends them at its next start to the server of the worlds, which tells the website's error log once per cause (`src/report.h` here, `src/reports.js` in forestcity-519-server). The report has addresses only, like `app+55e613`. To read them:

1. The error log names version and build. On GitHub open Actions, release, the run of that version, and load the artifacts `symbols-linux`, `symbols-windows` or `symbols-mac`. GitHub keeps them for 90 days: load them once after each release and keep them.
2. `python3 tools/crash_names.py <folder of it> report.txt`, or paste the report (data and stack) after the first line.

Only a build with a version (`GAME=0.2`) sends anything. To try it: `GRIDLOCK_REPORTS=http://127.0.0.1:<port>` names a server on this computer and lets a dev build report, too; with it `GRIDLOCK_CRASH=segv` (or `null`, `abort`, `throw`, `deep`, `thread`) breaks the game three seconds after the title.

## Trying it out

The Windows setup: `tools/setup_test.sh`, then `tools/setup_test.py`, on Windows or with `--run wine`. The disk image: a step of `.github/workflows/build.yml`.

`tools/update_test.py` with two builds of `tools/update_test.cpp`: good and bad updates, a kill at every step, tricks in the package. A full game can be pointed at a feed on the same computer with `GRIDLOCK_UPDATES=http://127.0.0.1:<port>/stable.json`; signatures count there, too. Other public key for such a build: `UPDATE_PUB=<file>`.
