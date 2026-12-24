# Ads in the game

Every ad on a billboard, a bus or a bus shelter comes from this folder.

## Add an ad

1. Put the picture into this folder.
2. Open `ads.json`, copy these lines to the top of the list, right after `"ads": [`, and change the words:

   ```json
   {
     "name": "The Corner Bakery",
     "picture": "corner-bakery.png",
     "where": "billboard"
   },
   ```

3. Run `python3 tools/ads.py check`. It says in plain words what is wrong. If the picture is a JPEG or too large, run `python3 tools/ads.py fix` and it is saved in the right way.
4. Run `python3 tools/ads.py preview` and look at `build/ads-preview.png`: every ad in its frame.

5. For an ad of a business, `check` also prints a line for `ads.txt` in the server's folder (forestcity-519-server). Add it there, or its views are not counted.

The ad is in the next version of the game you build. To take one down, delete its lines.

An ad for two kinds of spot needs two pictures, so it is there twice: same name, other `where`.

## How large the picture must be

| `where` | wide x high | what it is |
|---|---|---|
| `billboard` | 1000 x 500 | along the main roads, twice as wide as high |
| `bus-side` | 960 x 208 | a long strip under the windows of a bus |
| `bus-back` | 640 x 192 | the back of a bus |
| `shelter` | 400 x 576 | the poster at the end of a bus shelter, upright |

Larger is fine in the same shape, `fix` makes it smaller. Few words and large letters: people drive past.

## What else an ad can say

- `"owner"`: `"business"` is somebody else's ad. It shows only while playing online, and its views are counted. `"mine"` is your own and shows always. `"made-up"` is a joke that fills what is left. Without this line it is a business.
- `"from"` and `"until"`: first and last day, like `"2027-01-31"`.
- `"place"`: only there. A part of town (`"Wortley Village"`), or for billboards also a street or a corner. `python3 tools/ads.py places` lists them all.
- `"share"`: how many of every 100 spots of its kind it gets, 10 if you say nothing. If all of them together want more than 100, each gets less. With a place it is so many of the spots there.

Spots change on Mondays. The same ad never hangs twice side by side if there are enough others.

A broken ad is left out and the game says so once where it was started from. The others show. After a typing mistake in `ads.json` itself, such as a missing quote, the ads below it can be missing too; the game then names the line.

## Whose ads

This folder is public. Put a real business in here only when it has agreed. Everything marked `made-up` is invented; `tools/ads_art.py` draws those pictures and the ones for the game itself.

Where the billboards stand is in `cities/london-on.boards.json`.
