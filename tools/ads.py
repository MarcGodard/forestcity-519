#!/usr/bin/env python3
"""Looks after the ads of the game: ads/ads.json and the pictures beside it. How to add one: ads/README.md.

  python3 tools/ads.py check      says in plain words what is wrong, if anything
  python3 tools/ads.py fix        saves pictures anew that are no PNG, too large or saved in a rare way; the old file stays when its name is another one
  python3 tools/ads.py preview    build/ads-preview.png: every ad in its frame
  python3 tools/ads.py places     every word that "place" may be
Needs Pillow (python3-pil)."""
import datetime, json, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADS = ROOT + "/ads/"
CITY = "london-on"
FORM = {"billboard": (1000, 500), "bus-side": (960, 208), "bus-back": (640, 192), "shelter": (400, 576)}  # Ads::form in src/ads.h
KNOWN = {"name", "picture", "where", "owner", "from", "until", "place", "share"}
WHO = {"mine": "yours", "business": "a business, online only", "made-up": "made up"}


def load():
    """Every ad with its number in the file, and the text. What is no ad, or has a value of the wrong kind, is told here and left out, so the rest can rely on it."""
    try: raw = open(ADS + "ads.json", "rb").read()
    except OSError: sys.exit("There is no ads/ads.json.")
    try: text = raw.decode("utf-8-sig")
    except UnicodeDecodeError as e: sys.exit(f"ads.json is not saved as UTF-8: line {raw[:e.start].count(10) + 1} has a letter that cannot be read. Save it again as UTF-8, most editors ask for it under Save as.")
    try: l = json.loads(text)
    except json.JSONDecodeError as e:
        line = text.splitlines()[e.lineno - 1] if e.lineno <= len(text.splitlines()) else ""
        sys.exit(f"ads.json has a typing mistake at or just before line {e.lineno}: {line.strip()}\nMost often a comma is missing between two ads, or there is one too many after the last.")
    if not isinstance(l, dict) or not isinstance(l.get("ads"), list): sys.exit('ads.json must begin with { "ads": [ and list the ads in there.')
    good, bad = [], 0
    for n, a in enumerate(l["ads"], 1):
        if not isinstance(a, dict): print(f"WRONG  {n}.: this is no ad, it must be {{ ... }}."); bad += 1; continue
        kind = [k for k in KNOWN - {"share"} if k in a and not isinstance(a[k], str)]
        for k in sorted(kind): print(f'WRONG  {n}.: "{k}" must be words in quotes, not {json.dumps(a[k])}.')
        if kind: bad += 1
        else: good.append((n, a))
    return good, bad, text


def boards():
    try: return [b["name"] for b in json.load(open(f"{ROOT}/cities/{CITY}.boards.json"))["boards"]]
    except (OSError, ValueError, KeyError): return []
def districts():
    try: return [d[0] for d in json.load(open(f"{ROOT}/tools/cities/{CITY}.json"))["districts"]]
    except (OSError, ValueError, KeyError): return []
def slug(s): return re.sub("[^a-z0-9]+", "-", s.lower().encode("ascii", "replace").decode().replace("?", "-")).strip("-")[:40]


def rare(path):  # what Picture::load in src/ads.h does not read
    b = open(path, "rb").read(33)
    if b[:8] != b"\x89PNG\r\n\x1a\n": return "is not a PNG"
    deep, kind, lace = b[24], b[25], b[28]
    return "is saved in a way the game cannot read" if lace or not (deep == 8 or kind in (0, 3) and deep in (1, 2, 4)) else ""


def look(a):  # wrong: left out by the game. hint: shown all the same
    wrong, hint = [], []
    for k in a:
        if k not in KNOWN: hint.append(f'"{k}" is not a word the game knows')
    if not slug(a.get("name", "")): wrong.append('it needs a "name"')
    w, p, who = a.get("where"), a.get("picture"), a.get("owner", "business")
    if w not in FORM: wrong.append('"where" must be one of: ' + ", ".join(FORM))
    if who not in WHO: hint.append('"owner" must be mine, business or made-up. It is taken as business')
    day = {}
    for k in ("from", "until"):
        if a.get(k):
            try:
                if len(a[k]) != 10: raise ValueError
                day[k] = datetime.date.fromisoformat(a[k])
            except ValueError: wrong.append(f'"{k}" must be a date like 2027-01-31')
    if len(day) == 2 and day["from"] > day["until"]: wrong.append('"from" is after "until", so it would never show')
    elif day.get("until") and day["until"] < datetime.date.today(): hint.append(f"it ended on {day['until']} and does not show any more")
    elif day.get("from") and day["from"] > datetime.date.today(): hint.append(f"it starts on {day['from']}")
    s = a.get("share", 10)
    if not isinstance(s, (int, float)) or isinstance(s, bool): hint.append('"share" must be a number without quotes. It is taken as 10')
    elif s <= 0 and who != "made-up": wrong.append('with a "share" of 0 it never shows. Leave "share" out for 10 of every 100 spots')
    elif s > 100: hint.append('"share" is so many of every 100 spots, more than 100 is taken as 100')
    elif who == "made-up" and "share" in a: hint.append('"share" does nothing on a made-up ad: those take what is left')
    if a.get("place"):
        q = a["place"].upper()
        if w in ("bus-side", "bus-back"): hint.append('a bus drives everywhere, "place" does nothing')
        elif q not in districts() and not (w == "billboard" and any(q in b.upper() for b in boards())): wrong.append(f'there is no place "{a["place"]}". See: python3 tools/ads.py places')
    if not p or "/" in p: wrong.append('"picture" must be the name of a file in the folder ads'); return wrong, hint
    if not os.path.isfile(ADS + p): wrong.append(f"the picture {p} is not in the folder ads"); return wrong, hint
    from PIL import Image
    try:
        with Image.open(ADS + p) as im: im.load(); W, H = im.size
    except Exception: wrong.append(f"{p} cannot be opened as a picture"); return wrong, hint
    if w in FORM:
        fw, fh = FORM[w]; r = W / H / (fw / fh)
        if abs(r - 1) > .04:
            wrong.append(f"{p} has the wrong shape: it is {W} x {H}. For {w} it must be {fw} x {fh}, or larger in the same shape. Yours is too {'wide' if r > 1 else 'tall'}: about {round(H * fw / fh)} x {H} or {W} x {round(W * fh / fw)} would fit"); return wrong, hint
        if W > fw + 8 or H > fh + 8: wrong.append(f"{p} is larger than the game needs ({W} x {H}). Run: python3 tools/ads.py fix")
        elif W < fw * .6: hint.append(f"{p} is small ({W} x {H}) and will look soft. Best is {fw} x {fh}")
        if rare(ADS + p) and not any("fix" in q for q in wrong): wrong.append(f"{p} {rare(ADS + p)}. Run: python3 tools/ads.py fix")
    return wrong, hint


def check():
    l, bad, _ = load(); total = len(l) + bad; seen = {}; pages = 0; count = []
    for n, a in l:
        wrong, hint = look(a); w = a.get("where"); t = f'{n}. {a.get("name", "(no name)")} ({a.get("where", "nowhere")})'; k = (slug(a.get("name", "")), w)
        if k in seen: hint.append(f"number {seen[k]} has the same name and spot: their views are counted together")
        seen.setdefault(k, n)
        if w in FORM and not wrong:
            pages += (FORM[w][0] + 8) * (FORM[w][1] + 8)
            if a.get("owner", "business") not in ("mine", "made-up") and "/".join(k) not in count: count.append("/".join(k))
        for m in wrong: print(f"WRONG  {t}: {m}.")
        for m in hint: print(f"note   {t}: {m}.")
        bad += bool(wrong)
    if pages > 8 * 2048 ** 2: print("WRONG  too many pictures: the last ones will be left out."); bad += 1
    print(f"{total} ads, " + ("all good." if not bad else f"{bad} with something wrong. The game leaves those out and shows the others."))
    if count: print("\nSo that their views are counted, these lines must be in ads.txt of the server (forestcity-519-server):"); [print("  " + c) for c in count]
    return bad


def fix():
    from PIL import Image, ImageOps
    l, _, text = load(); n = 0
    for _, a in l:
        p, w = a.get("picture"), a.get("where")
        if w not in FORM or not p or "/" in p or not os.path.isfile(ADS + p): continue
        try: im = ImageOps.exif_transpose(Image.open(ADS + p)); im.load()
        except Exception: continue
        fw, fh = FORM[w]
        if abs(im.width / im.height / (fw / fh) - 1) > .04: continue  # what to cut off is for a person to say
        big = im.width > fw + 8 or im.height > fh + 8
        if not big and not rare(ADS + p): continue
        if im.mode in ("P", "LA", "PA", "RGBA"): im = im.convert("RGBA"); q = Image.new("RGBA", im.size, "white"); q.alpha_composite(im); im = q
        im = im.convert("RGB"); im = im.resize((fw, fh), Image.LANCZOS) if big else im
        o = os.path.splitext(p)[0] + ".png"
        if o != p and os.path.exists(ADS + o): print(f"{p}: there is already a {o}, so nothing was done. Give one of them another name."); continue
        im.save(ADS + o, optimize=True); n += 1; print(f"{p}: saved as {o}, {im.width} x {im.height}")
        if o != p: text = re.sub(r'("picture"\s*:\s*)' + re.escape(json.dumps(p, ensure_ascii=False)), lambda m: m[1] + json.dumps(o, ensure_ascii=False), text); print(f"  ads.json now says {o}. {p} is not needed any more")
    open(ADS + "ads.json", "w", encoding="utf-8").write(text); print("Nothing to do." if not n else f"{n} done."); check()


def preview():
    from PIL import Image, ImageDraw, ImageFont
    l, _, _ = load(); font = ImageFont.truetype(ROOT + "/linux/fonts/BarlowCondensed-Bold.ttf", 22); cells = {w: [] for w in FORM}; size = {"billboard": (480, 240), "bus-side": (480, 104), "bus-back": (320, 96), "shelter": (200, 288)}
    for _, a in l:
        if a.get("where") not in FORM: continue
        w = a["where"]; pw, ph = size[w]; wrong, _ = look(a); c = Image.new("RGB", (pw + 40, ph + 78), 0xD8DCE0); d = ImageDraw.Draw(c); x, y = 20, 14
        if w == "billboard": d.rectangle((x - 6, y - 6, x + pw + 5, y + ph + 5), "#2f3538"); d.rectangle((x - 6, y + ph + 6, x + pw + 5, y + ph + 11), "#5a6266"); [d.rectangle((x + k, y + ph + 12, x + k + 9, y + ph + 26), "#4a3d30") for k in (30, 170, 310, 440)]
        elif w == "shelter": d.rectangle((x - 9, y - 9, x + pw + 8, y + ph + 20), "#8b9296")
        else: d.rectangle((0, 0, pw + 40, ph + 30), "#f4f4f0"); d.rectangle((x - 2, y - 2, x + pw + 1, y + ph + 1), "#9aa0a2")
        try: c.paste(Image.open(ADS + a["picture"]).convert("RGB").resize((pw, ph), Image.LANCZOS), (x, y))
        except Exception: d.rectangle((x, y, x + pw, y + ph), "#b9b6ac")
        if wrong: d.line((x, y, x + pw, y + ph), "red", 6); d.line((x, y + ph, x + pw, y), "red", 6)
        d.text((x - 8, ph + 38), a.get("name", "")[:int(pw / 9)], "#101418", font=font); d.text((x - 8, ph + 57), "WRONG, see check" if wrong else WHO.get(a.get("owner", "business"), WHO["business"]), "red" if wrong else "#50585e", font=font); cells[w].append(c)
    rows, W = [], 1680
    for w, q in cells.items():
        if not q: continue
        n = W // q[0].width; t = Image.new("RGB", (W, 34), 0xD8DCE0); ImageDraw.Draw(t).text((12, 6), w.upper(), "#101418", font=font); rows.append(t)
        for i in range(0, len(q), n):
            r = Image.new("RGB", (W, q[0].height), 0xD8DCE0); [r.paste(c, (k * c.width, 0)) for k, c in enumerate(q[i:i + n])]; rows.append(r)
    if not rows: sys.exit("No ads to show.")
    im = Image.new("RGB", (W, sum(r.height for r in rows))); y = 0
    for r in rows: im.paste(r, (0, y)); y += r.height
    os.makedirs(ROOT + "/build", exist_ok=True); im.save(ROOT + "/build/ads-preview.png"); print(ROOT + "/build/ads-preview.png")


def places():
    print("Parts of town, for billboards and shelters:"); print("  " + ", ".join(d.title() for d in districts()))
    print("Billboards. A few words of the name are enough, a street for all along it:"); [print("  " + b) for b in boards()]


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) == 2 else ""
    if what == "check": sys.exit(1 if check() else 0)
    if what not in ("fix", "preview", "places"): sys.exit(__doc__)
    {"fix": fix, "preview": preview, "places": places}[what]()
