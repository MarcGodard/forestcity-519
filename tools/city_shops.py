"""Shops of a city: what is written over each door, and which wall it is on. Used by city_bake.py.

A business that is one of a kind keeps its name. A chain (tagged as a brand, or the same name three times) gets an
invented one, the same for all its branches: from "chains" (by kind) in tools/cities/<name>.json, else "chain_words"
or neutral words put before a noun for the kind. Offices of single persons show what they are, not who.
"""
import difflib, math, re, unicodedata
from collections import Counter, defaultdict

import numpy as np
from shapely import STRtree
from shapely.geometry import LineString, Point

# kind: (trade letter of the window behind it, see shopLite in kit_city.inc; what to call it without a name; nouns for a chain)
KINDS = {
    "coffee": ("y", "COFFEE", ["COFFEE", "COFFEE HOUSE", "BEAN CO."]), "bakery": ("y", "BAKERY", ["BAKERY", "BREAD CO."]), "burger": ("r", "BURGERS", ["BURGERS", "BURGER BAR"]),
    "chicken": ("r", "CHICKEN", ["CHICKEN", "CHICKEN SHACK"]), "sub": ("d", "SANDWICHES", ["SUBS", "SANDWICH CO."]), "pizza": ("p", "PIZZA", ["PIZZA", "SLICE CO.", "PIZZERIA"]),
    "tacos": ("r", "TACOS", ["BURRITOS", "TAQUERIA"]), "asian": ("r", "NOODLES", ["NOODLE HOUSE", "WOK"]), "grill": ("r", "GRILL", ["GRILL HOUSE", "TAVERN", "KITCHEN"]),
    "food": ("r", "RESTAURANT", ["KITCHEN", "DINER", "EATERY"]), "icecream": ("y", "ICE CREAM", ["ICE CREAM", "SCOOPS"]), "sweets": ("g", "SWEETS", ["CANDY CO.", "SWEETS"]),
    "bar": ("b", "BAR", ["TAPROOM", "ALE HOUSE"]), "bank": ("o", "BANK", ["SAVINGS BANK", "TRUST", "CREDIT CO."]), "loans": ("o", "CASH LOANS", ["CASH", "LOANS"]),
    "pharmacy": ("x", "PHARMACY", ["PHARMACY", "DRUG CO.", "APOTHECARY"]), "gas": ("d", "GAS", ["GAS", "FUELS", "PETROLEUM"]), "corner": ("d", "VARIETY", ["VARIETY", "QUICK STOP", "CORNER STORE"]),
    "grocery": ("g", "GROCERIES", ["FOODS", "GROCERS", "FOOD MARKET"]), "liquor": ("b", "BEER & WINE", ["WINE CO.", "BOTTLE SHOP"]), "dollar": ("s", "DOLLAR STORE", ["DOLLAR DAYS", "BARGAINS"]),
    "department": ("c", "DEPARTMENT STORE", ["DEPARTMENT STORE", "MERCANTILE"]), "clothes": ("c", "CLOTHING", ["CLOTHING CO.", "OUTFITTERS", "THREADS", "APPAREL"]), "shoes": ("h", "SHOES", ["SHOES", "FOOTWEAR"]),
    "jewels": ("j", "JEWELLERY", ["JEWELLERS", "GOLD & SILVER"]), "beauty": ("n", "BEAUTY", ["BEAUTY", "SKIN & NAILS"]), "hair": ("n", "HAIR", ["HAIR CO.", "CUTS"]),
    "optician": ("x", "EYEWEAR", ["EYEWEAR", "OPTICAL"]), "phones": ("e", "PHONES", ["WIRELESS", "MOBILE", "PHONE CO."]), "electronics": ("e", "ELECTRONICS", ["ELECTRONICS", "COMPUTERS"]),
    "games": ("v", "GAMES", ["GAMES", "HOBBIES"]), "books": ("o", "BOOKS", ["BOOKS", "PAPER CO."]), "sports": ("s", "SPORTS", ["SPORTING GOODS", "OUTDOORS"]), "vape": ("s", "VAPE SHOP", ["VAPOUR CO."]),
    "cannabis": ("s", "CANNABIS", ["CANNABIS CO.", "LEAF"]), "pets": ("s", "PET SUPPLIES", ["PET SUPPLY", "PET FOODS"]), "vet": ("x", "VETERINARY", ["ANIMAL CLINIC"]), "flowers": ("u", "FLOWERS", ["FLOWERS", "FLORISTS"]),
    "hardware": ("o", "HARDWARE", ["HARDWARE", "BUILDING SUPPLY"]), "paint": ("o", "PAINT", ["PAINT", "COLOUR CO."]), "furniture": ("f", "FURNITURE", ["FURNITURE", "HOME CO.", "MATTRESS CO."]),
    "auto": ("o", "AUTO REPAIR", ["AUTO", "TIRE & LUBE", "AUTO GLASS"]), "cars": ("o", "CARS", ["MOTORS", "AUTO SALES"]), "rental": ("o", "RENTALS", ["RENTALS", "CAR RENTAL"]), "storage": ("o", "STORAGE", ["STORAGE"]),
    "gifts": ("s", "GIFTS", ["GIFTS", "CARDS & GIFTS"]), "thrift": ("c", "THRIFT STORE", ["THRIFT", "SECOND HAND"]), "music": ("v", "MUSIC", ["MUSIC"]), "travel": ("o", "TRAVEL", ["TRAVEL"]),
    "print": ("o", "PRINTING", ["PRINT & SHIP", "COPIES"]), "laundry": ("l", "CLEANERS", ["CLEANERS", "LAUNDRY"]), "health": ("x", "CLINIC", ["HEALTH", "WELLNESS"]), "gym": ("o", "GYM", ["FITNESS", "GYM"]),
    "stage": ("v", "THEATRE", ["CINEMAS", "PICTURES"]), "tattoo": ("n", "TATTOO", ["TATTOO"]), "civic": ("i", "CITY OF LONDON", []), "fire": ("m", "FIRE STATION", []), "office": ("o", "OFFICES", ["GROUP", "SERVICES", "PARTNERS"]), "shop": ("s", "SHOP", ["TRADING CO.", "SUPPLY CO."])}
# what one can buy there, see src/shopping.h: f meal c coffee b drink g groceries p first aid l lottery w clothes h haircut s bat k pawnbroker a repairs x cars
SELLS = {k: ord(c) for c, l in {"f": "burger chicken sub pizza tacos asian grill food", "c": "coffee bakery icecream sweets", "b": "bar liquor", "g": "grocery", "p": "pharmacy health", "l": "corner gas",
                                "w": "clothes shoes thrift department", "h": "hair beauty", "s": "sports hardware", "k": "loans jewels", "a": "auto", "x": "cars"}.items() for k in l.split()}
# one person's office, or as good as: only this is shown
PRIVATE = {"dentist": "DENTIST", "doctors": "DOCTOR", "clinic": "CLINIC", "lawyer": "LAW OFFICE", "accountant": "ACCOUNTANT", "tax_advisor": "TAX OFFICE", "financial_advisor": "FINANCIAL ADVICE", "financial": "FINANCIAL ADVICE",
           "insurance": "INSURANCE", "estate_agent": "REAL ESTATE", "therapist": "THERAPY", "notary": "NOTARY", "physiotherapist": "PHYSIOTHERAPY", "massage": "MASSAGE", "architect": "ARCHITECT", "psychotherapist": "THERAPY",
           "counselling": "COUNSELLING", "chiropractor": "CHIROPRACTOR", "optometrist": "OPTOMETRIST", "alternative": "WELLNESS", "podiatrist": "FOOT CLINIC", "midwife": "MIDWIVES", "psychologist": "THERAPY", "rehabilitation": "PHYSIOTHERAPY",
           "surveyor": "SURVEYORS", "funeral_directors": "FUNERAL HOME", "laboratory": "MEDICAL LAB", "audiologist": "HEARING CLINIC", "hearing_aids": "HEARING CLINIC", "medical_supply": "MEDICAL SUPPLY", "politician": "OFFICE",
           "speech_therapist": "THERAPY", "occupational_therapist": "THERAPY", "dental_technician": "DENTURES", "denturist": "DENTURES"}
PERSON = re.compile(r"\bDRS?\b\.?|\b(DDS|DMD|MD|RMT|CPA|LL\.?B|PHD|ESQ|DVM|BARRISTERS?|SOLICITORS?|ATTORNEYS?|LAWYERS?|LAW|NOTARY|THERAPIST|PSYCHOLOG\w*|PSYCHOTHERAP\w*|DENTAL|DENTISTRY|DENTURE\w*|CHIROPRACTIC)\b")
SHOP = {"coffee": "coffee", "tea": "coffee", "bakery": "bakery", "pastry": "bakery", "convenience": "corner", "kiosk": "corner", "newsagent": "corner", "tobacco": "vape", "e-cigarette": "vape", "supermarket": "grocery", "greengrocer": "grocery",
        "butcher": "grocery", "seafood": "grocery", "deli": "grocery", "cheese": "grocery", "farm": "grocery", "frozen_food": "grocery", "health_food": "grocery", "spices": "grocery", "food": "grocery", "wholesale": "grocery", "confectionery": "sweets",
        "chocolate": "sweets", "ice_cream": "icecream", "alcohol": "liquor", "wine": "liquor", "beverages": "liquor", "brewing_supplies": "liquor", "variety_store": "dollar", "department_store": "department", "general": "department",
        "clothes": "clothes", "boutique": "clothes", "fashion": "clothes", "bag": "clothes", "leather": "clothes", "fashion_accessories": "clothes", "tailor": "clothes", "fabric": "furniture", "wool": "furniture", "sewing": "furniture", "shoes": "shoes", "shoe_repair": "shoes",
        "jewelry": "jewels", "watches": "jewels", "pawnbroker": "jewels", "gold_buyer": "jewels", "beauty": "beauty", "cosmetics": "beauty", "perfumery": "beauty", "nails": "beauty", "tanning": "beauty", "hairdresser": "hair", "barber": "hair", "hairdresser_supply": "hair",
        "optician": "optician", "mobile_phone": "phones", "telecommunication": "phones", "electronics": "electronics", "computer": "electronics", "hifi": "electronics", "appliance": "electronics", "camera": "electronics", "photo": "electronics", "vacuum_cleaner": "electronics",
        "video": "games", "video_games": "games", "games": "games", "toys": "games", "model": "games", "hobby": "games", "books": "books", "stationery": "books", "sports": "sports", "outdoor": "sports", "bicycle": "sports", "fishing": "sports", "golf": "sports", "swimming_pool": "sports",
        "cannabis": "cannabis", "pet": "pets", "pet_grooming": "pets", "florist": "flowers", "garden_centre": "flowers", "hardware": "hardware", "doityourself": "hardware", "trade": "hardware", "electrical": "hardware", "plumber": "hardware", "locksmith": "hardware",
        "tool_hire": "rental", "paint": "paint", "furniture": "furniture", "bed": "furniture", "carpet": "furniture", "flooring": "furniture", "kitchen": "furniture", "bathroom_furnishing": "furniture", "interior_decoration": "furniture", "curtain": "furniture", "lighting": "furniture",
        "houseware": "furniture", "tiles": "furniture", "fireplace": "furniture", "window_blind": "furniture", "antiques": "thrift", "second_hand": "thrift", "charity": "thrift", "car": "cars", "motorcycle": "cars", "truck": "cars", "trailer": "cars", "car_repair": "auto",
        "car_parts": "auto", "tyres": "auto", "car_wash": "auto", "rental": "rental", "storage_rental": "storage", "gift": "gifts", "party": "gifts", "art": "gifts", "frame": "gifts", "craft": "gifts", "candles": "gifts", "religion": "gifts", "music": "music",
        "musical_instrument": "music", "travel_agency": "travel", "copyshop": "print", "printing": "print", "laundry": "laundry", "dry_cleaning": "laundry", "massage": "beauty", "tattoo": "tattoo", "nutrition_supplements": "health", "herbalist": "health", "money_lender": "loans",
        "gas": "gas", "chemist": "pharmacy", "outpost": "print"}
AMENITY = {"cafe": "coffee", "bar": "bar", "pub": "bar", "nightclub": "bar", "bank": "bank", "money_transfer": "loans", "bureau_de_change": "loans", "payday_loan": "loans", "pharmacy": "pharmacy", "cinema": "stage", "theatre": "stage", "arts_centre": "stage", "fuel": "gas",
           "ice_cream": "icecream", "veterinary": "vet", "car_wash": "auto", "car_rental": "rental", "vehicle_inspection": "auto"}
FOOD = [("pizza", r"pizz"), ("burger", r"burger"), ("chicken", r"chicken|wings"), ("sub", r"sandwich|sub\b|subs\b|deli|bagel"), ("tacos", r"mexic|taco|burrito|tex"), ("coffee", r"coffee|donut|doughnut|tea\b|bubble"), ("icecream", r"ice.?cream|frozen|gelato|dessert"),
        ("asian", r"chin|sushi|japan|thai|viet|korea|asian|noodle|ramen|pho\b|wok"), ("grill", r"steak|grill|bbq|barbe|american|rib")]
PUBLIC = {"library", "fire_station", "school", "college", "university", "community_centre", "townhall", "courthouse", "post_office", "arts_centre", "bus_station", "police"}
SKIP = {"vacant", "erotic", "yes;vacant", "funeral_directors", "weapons"}
RUDE = re.compile(r"FUCK|SHIT|CUNT|BITCH|\bASS\b|ARSE|DICK'?S\b|COCK\b|\bTIT|BOOB|\bSEX|PORN|XXX|NUDE|STRIP CLUB|\bADULT|WHORE|SLUT|\bCUM\b|NAZI|\bKKK\b|STAG SHOP|MASSAGE PARL|MANURE|FIREARM|\bGUNS?\b|\bDISNEY\b")
PLAIN = ["MAIN", "CENTRAL", "UNION", "PARK", "NORTHSIDE", "CORNER", "MAPLE", "GRAND", "RIVERSIDE", "HILLTOP", "STATION", "GARDEN", "LAKESIDE", "SUNRISE", "MEADOW", "OLD MILL", "BRIDGE", "WESTWAY", "ELM", "JUBILEE"]
CAP = 30


def flat(s): return re.sub(r"[^A-Z0-9]", "", fold(s))


def words_of(s): return " " + " ".join(re.sub(r"[^A-Z0-9]+", " ", fold(s).replace("'", "").replace("&", "")).split()) + " "


def fold(s):
    s = unicodedata.normalize("NFKD", s.replace("ß", "ss").replace("ø", "o").replace("æ", "ae").replace("’", "'").replace("`", "'").replace("–", "-").replace("—", "-"))
    return "".join(c for c in s if not unicodedata.combining(c)).upper()


def latin(s):
    """The part of a name a sign painter here has letters for, or ""."""
    s = fold(s)
    foreign = sum(c.isalpha() and ord(c) > 127 for c in s)
    if foreign and (m := re.search(r"\(([A-Z0-9 .'&-]{3,})\)", s)): s = m[1]
    s = re.sub(r"\([^)]*\)", " ", s.replace("+", " & ").replace("@", " AT ").replace("/", " "))
    s = re.sub(r"[^A-Z0-9 .'&-]", " ", s)
    s = re.sub(r"\b(INC|LTD|LIMITED|INCORPORATED|CORP|LLP|LP)\b\.?", " ", s)
    s = re.sub(r"\s+", " ", s).strip(" .-&'")
    s = re.sub(r"\s[-.](?=\s)", " -", s)
    if len(s) > CAP and " - " in s: s = s.split(" - ")[0].strip()
    while len(s) > CAP and " " in s: s = s[:s.rindex(" ")].rstrip(" .-&'")
    s = re.sub(r"( (AND|OF|THE|FOR|AT|IN|DE))+$", "", s)
    return s if 2 <= len(s) <= CAP and re.search("[A-Z0-9]", s) else ""


def kind_of(t):
    a, s = t.get("amenity"), t.get("shop")
    if public(t): return "fire" if a == "fire_station" else "civic"
    if a in ("restaurant", "fast_food", "food_court") or (a == "cafe" and t.get("cuisine")):
        for text in (t.get("cuisine", "").lower(), t.get("name", "").lower()):
            for k, r in FOOD:
                if re.search(r, text): return k
        return "coffee" if a == "cafe" else "food"
    if a in ("bar", "pub") and re.search(r"\bcaf[eé]|restaurant|sushi|japanese|spice|kitchen|eatery|diner\b", t.get("name", "").lower()):  # licensed, but people eat there
        return next((k for k, r in FOOD if k in ("coffee", "asian") and re.search(r, t["name"].lower())), "coffee" if re.search(r"caf[eé]", t["name"].lower()) else "food")
    if a in AMENITY: return AMENITY[a]
    if s: return SHOP.get(s, "shop")
    if t.get("leisure") == "fitness_centre": return "gym"
    if "craft" in t: return {"brewery": "bar", "distillery": "bar", "bakery": "bakery", "caterer": "food", "shoemaker": "shoes", "jeweller": "jewels", "photographer": "electronics", "printer": "print", "tailor": "clothes"}.get(t["craft"], "hardware")
    return "health" if t.get("healthcare") or a in ("clinic", "doctors", "dentist") else "office"


def private(t):
    if public(t): return None
    for k in (t.get("amenity"), t.get("healthcare"), t.get("office"), t.get("shop")):
        if k in PRIVATE: return PRIVATE[k]
    n = fold(t.get("name", ""))
    if (m := PERSON.search(n)) and not any(k in t for k in ("cuisine", "brand")) and t.get("amenity") not in ("restaurant", "fast_food", "bar", "pub", "cafe"):
        if re.search("LAW|BARRIST|SOLICIT|ATTORN|LL", m[0]): return "LAW OFFICE"
        if re.search("DENT|DDS|DMD", m[0]): return "DENTIST"
        return {"vet": "VETERINARY", "pharmacy": "PHARMACY", "optician": "OPTOMETRIST"}.get(kind_of(t), "CLINIC" if kind_of(t) == "health" else KINDS[kind_of(t)][1])
    return None


def public(t): return t.get("amenity") in PUBLIC and (t.get("name") or t.get("amenity") == "fire_station") and t.get("amenity") != "police"


def wanted(t):
    if public(t): return True
    if not t.get("name") or t.get("shop") in SKIP or t.get("amenity") in ("hospital", "stripclub", "brothel") or t.get("healthcare") == "hospital": return False
    if t.get("office") in ("government", "diplomatic", "vacant", "political_party", "religion"): return False
    return "shop" in t or "craft" in t or "office" in t or "healthcare" in t or t.get("leisure") == "fitness_centre" or t.get("amenity") in AMENITY or t.get("amenity") in ("restaurant", "fast_food", "dentist", "clinic", "doctors")


def near(a, b): return a == b or (len(a) > 5 and len(b) > 5 and (a in b or b in a)) or (abs(len(a) - len(b)) < 6 and difflib.SequenceMatcher(None, a, b).ratio() > .84)


class Names:
    """Is one of many names like this one? near() for each would take minutes: how many letters they share says for most that they are not."""
    ABC = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
    def __init__(s, L): s.L = list(L); s.n = np.array([len(r) for r in s.L]); s.M = np.array([s.count(r) for r in s.L]); s.long = "|".join(r for r in s.L if len(r) > 5); s.of = [r for r in s.L if len(r) > 5]
    def count(s, r): return [r.count(c) for c in s.ABC]
    def like(s, a):
        if len(a) > 5 and (a in s.long or any(r in a for r in s.of)): return True
        k = np.flatnonzero((np.abs(s.n - len(a)) < 6) & (2 * np.minimum(s.M, s.count(a)).sum(1) > .84 * (s.n + len(a))))
        return any(near(a, s.L[i]) for i in k)


def name_all(L, cfg):
    """L: tags of the wanted ones. Returns what to show for each, (kind, text, chain), and {invented: (kind, branches, names)}."""
    par = {}
    def top(i):
        while par.setdefault(i, i) != i: i = par[i]
        return i
    key = []
    for t in L:
        n = "n:" + flat(t.get("name", "")) + (str(len(key)) if public(t) else ""); key.append(n); top(n)  # five schools of one name are no chain
        for q in () if public(t) else (t.get("brand:wikidata"), t.get("brand") and "n:" + flat(t["brand"])):
            if q: par[top(q)] = top(n)
    count = Counter(top(k) for k in key)
    brand = {top(k) for k, t in zip(key, L) if not public(t) and (t.get("brand") or t.get("brand:wikidata"))}
    chain = brand | {k for k, n in count.items() if n >= 3}
    # branches nobody tagged: "Name Wellington Road"
    stem = {}; sure = set(); kinds = defaultdict(set)
    for t, k in zip(L, key):
        if top(k) in chain: kinds[top(k)].add(kind_of(t))
        if top(k) in chain and len(k) > 6: stem[words_of(t["name"])] = top(k)
    for n in cfg.get("chain_names", []): r = top("n:" + flat(n)); chain.add(r); stem[words_of(n)] = r; sure.add(words_of(n))
    group = []
    for t, k in zip(L, key):
        g = top(k)
        if g not in chain and not public(t):
            f = words_of(t["name"])
            hit = [s for s in stem if s in f and (s in sure or kind_of(t) in kinds[stem[s]]) and (f.startswith(s) or len(s) > 9 or s in sure and kind_of(t) in ("cars", "auto"))]  # "Airport Hyundai"
            if hit: g = stem[max(hit, key=len)]
        group.append(top(g) if g in par else g)
    chain = {top(k) for k in chain}
    by = defaultdict(list)
    for i, g in enumerate(group):
        if g in chain: by[g].append(i)
    real = {flat(t[k]) for t in L for k in ("name", "brand", "operator") if t.get(k)} | {flat(n) for n in cfg.get("chain_avoid", [])} | {flat(n) for n in cfg.get("chain_names", [])}
    real.discard(""); known = Names(real)
    words = cfg.get("chain_words", PLAIN)
    used, made, new = set(), {}, {}
    same = defaultdict(str)  # real names of a kind, run together: none of them may share the local word
    for t in L: same[kind_of(t)] += " " + fold(t.get("name", ""))
    def good(n, k, w=None): return n not in used and len(n) <= 24 and not (w and re.search(rf"\b{re.escape(w)}\b", same[k])) and not known.like(flat(n))
    for g, I in sorted(by.items(), key=lambda q: (-len(q[1]), q[0])):
        short = min((L[i]["name"] for i in I), key=len)  # what the shop itself is, not its petrol pumps
        k = max(Counter(kind_of(L[i]) for i in I).items(), key=lambda q: (q[0] != "gas", any(kind_of(L[i]) == q[0] and L[i]["name"] == short for i in I), q[1]))[0]
        n = next((n for n in cfg.get("chains", {}).get(k, []) if good(n, k)), None)
        at = sum(map(ord, g))
        for j in range(len(words) * 3):
            if n: break
            w, nouns = words[(at + j * 7) % len(words)], KINDS[k][2]
            c = f"{w} {nouns[(at + j) % len(nouns)]}"
            if good(c, k, w) and sum(u.startswith(w + " ") for u in used) < 14 + j // len(words): n = c
        n = n or KINDS[k][1]
        used.add(n); new[g] = (k, n); made[n] = (k, len(I), sorted({L[i]["name"] for i in I}))
    out = []
    for t, g in zip(L, group):
        k = kind_of(t); p = private(t)
        # Post offices are civic buildings, so they skip the usual chain aliases.
        if t.get("amenity") == "post_office" and words_of(t.get("name", "")) in sure:
            out.append((k, "POST OFFICE", True)); continue
        if g in new and not p: out.append((k, new[g][1], True)); continue
        if p: out.append((k, p, False)); continue
        n = latin(t.get("name", ""))
        if public(t) and (m := re.match(r"(?:LONDON )?(PUBLIC LIBRARY|LIBRARY)\s*-\s*(.+)", fold(t.get("name", "")))): n = latin(m[2] + " LIBRARY")
        if sum(c.isalpha() and ord(c) > 127 for c in fold(t.get("name", ""))) and len(n) < 4: n = latin(t.get("name:en", ""))
        if n and RUDE.search(n): out.append(None); continue
        out.append((k, n or KINDS[k][1], False))
    return out, made


def seat(shops, B, roads, soft):
    """shops: (x, z, building's own outline or None, street, kind, text, chain, rank: 0 its front is known, 1 mapped by hand, 2 from a list that also has who is upstairs). Returns {index in B: [(wall, share along it, kind, text, chain)]} and how many found no place."""
    st = STRtree([b[0] for b in B])
    lines = [LineString(r["p"]) for r in roads]; rt = STRtree(lines)
    open_ = STRtree(soft) if soft else None
    seats, lost, walls = defaultdict(list), Counter(), {}
    def look(i):  # of each wall: ends, outward, how good a shop front, street names before it
        if i in walls: return walls[i]
        P = np.array(B[i][0].exterior.coords)[:-1]; W = []
        for e in range(len(P)):
            a, b = P[e], P[(e + 1) % len(P)]; L = math.hypot(*(b - a))
            if L < 3.4: continue
            o = np.array([(b - a)[1], -(b - a)[0]]) / L; m = (a + b) / 2; pay = 0.0; names = {}
            if any(j != i and B[j][0].distance(Point(m + o * 2.2)) < .3 for j in st.query(Point(m + o * 2.2).buffer(1))): pay += 40
            far = 60.0
            for j in rt.query(LineString([m + o * 2, m + o * 45]).buffer(12)):
                w = lines[j].interpolate(lines[j].project(Point(m))); v = np.array([w.x, w.y]) - m; d = math.hypot(*v)
                if d < 60 and float(v @ o) > .7 * d: far = min(far, d); names[roads[j]["name"]] = min(d, names.get(roads[j]["name"], 99))
            lot = open_ is not None and len(open_.query(Point(m + o * 9), predicate="intersects", distance=None)) > 0
            if lot: far = min(far, 22)
            W.append((e, a, b, L, pay + far * .25 - (4 if B[i][5] >> e & 1 and e < 32 else 0), names, lot and not pay))
        walls[i] = W
        return W
    want = defaultdict(list)
    for q in shops:
        x, z, own = q[0], q[1], q[2]
        p = Point(x, z)
        near_ = [i for i in st.query(p.buffer(14)) if not B[i][10]]  # nothing hangs from the upper storeys
        if not near_: lost["no building"] += 1; continue
        i = min(near_, key=lambda i: (B[i][0].distance(p) + (6 if B[i][1] & 63 == 1 else 0), -B[i][0].area))
        if "type=" in B[i][11] or B[i][1] & 63 in (8, 13): lost["a landmark"] += 1; continue
        want[i].append(q)
    for i, l in want.items():
        W = look(i); room = {w[0]: w[3] for w in W}
        l.sort(key=lambda q: (q[4] not in ("civic", "fire"), q[7], q[6], q[5]))  # its own name before a chain's, where there is no room for all
        for x, z, own, street, kind, text, chain, rank in l:
            p = np.array([x, z]); best = None; door = min((LineString((a, b)).distance(Point(p)) for _, a, b, _, _, _, lot in W if lot), default=99) if not own else 99  # mapped at a wall on the parking lot: entered from there, whatever street the address says
            for e, a, b, L, pay, names, lot in W:
                t = float((p - a) @ (b - a)) / (L * L); u = min(1, max(0, t)); d = math.hypot(*(a + (b - a) * u - p))
                if d > 16 and len(l) > 8 and B[i][0].area > 4000: continue  # deep inside a mall
                c = pay + (d * .6 if not own else min(14, 90 / L))
                if street and street in names and not (door < 6 and d > door + 8): c -= 12
                if room[e] < (6 if rank > 1 else 3.4): c += 60
                if best is None or c < best[0]: best = (c, e, u if not own else .5)
            if best is None or best[0] > 58: lost["inside, or walls full"] += 1; continue
            _, e, u = best; room[e] -= 4.0
            seats[i].append((e, u, kind, text, chain, x, z))
    return seats, lost
