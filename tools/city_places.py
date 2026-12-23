"""Businesses from Overture Maps (places, open data) that OpenStreetMap does not have yet, in the shape of its nodes. Used by city_bake.py.

  uv run --with overturemaps overturemaps download --bbox=W,S,E,N -f geojsonseq --type=place -o citydata/<name>/overture/place.jsonl

Only what has a door on the street: sure to exist, not closed, and of a kind listed here.
"""
import json, math, os, re
from collections import Counter

import city_shops as shops

SURE = .8
# these words sit inside others: "tire" in retirement, "pet_store" in carpet_store. No front on a street, or not what it sounds like
NOT = re.compile(r"retirement|fabricat|manufactur|wholesal|supplier|bankruptcy|bookkeep|lawn_|auto_(insurance|loan|security|company)|surgical|coaching|department_of|carpet_clean|furniture_assembly|vehicle_shipping|_installation$|restaurant_equipment|gardener|botanical|fingerprint|aircraft|forklift|trainer|estate_planning")
# somebody's own name and nothing else: a salesman or an agent, not a shop
SELF = re.compile(r"(Aaron|Adam|Alex|Amanda|Amy|Andrea|Andrew|Angela|Anna|Anthony|Ashley|Barb|Ben|Brian|Bruce|Carol|Chris|Christine|Christopher|Cindy|Craig|Dan|Daniel|Dave|David|Debbie|Donna|Doug|Emily|Eric|Frank|Gary|George|Greg|Heather|James|Jason|Jeff|Jennifer|Jessica|Jim|Joe|John|Jon|Jonathan|Joseph|Josh|Julie|Karen|Kate|Kelly|Ken|Kevin|Kim|Kyle|Laura|Linda|Lisa|Lori|Mark|Mary|Matt|Matthew|Melissa|Michael|Michelle|Mike|Nancy|Nick|Nicole|Pamela|Pat|Paul|Peter|Rebecca|Richard|Rob|Robert|Ron|Ryan|Sam|Sandra|Sara|Sarah|Scott|Sean|Sharon|Stephanie|Stephen|Steve|Steven|Susan|Tim|Tom|Tracy|William) (Ma?c)?[A-Z][a-z]+(?<!s)")
# last part of its category -> tag; the first that fits
KINDS = [(re.compile(a), k, v) for a, k, v in (
    (r"(auto|truck|vehicle|motorcycle)_dealer$", "shop", "car"), (r"hair_removal", "shop", "beauty"), (r"salad_bar", "amenity", "fast_food"), (r"carpet_store", "shop", "furniture"), (r"dentistry", "amenity", "dentist"),
    (r"pharmacy|drugstore", "amenity", "pharmacy"), (r"coffee|cafe$|bubble_tea|tea_room|donut|internet_cafe", "amenity", "cafe"), (r"bakery|bagel|cupcake", "shop", "bakery"), (r"ice_cream|gelato|dessert", "amenity", "ice_cream"),
    (r"chocolatier|candy", "shop", "confectionery"), (r"fast_food|pizza|sandwich|burger|chicken|taco|hot_dog|doner|falafel|smoothie|delicatessen", "amenity", "fast_food"), (r"pub$|gastropub", "amenity", "pub"),
    (r"(^|_)bar$|lounge|brewery|beer|dance_club|winery|distillery", "amenity", "bar"), (r"restaurant|diner|steakhouse|buffet|pancake", "amenity", "restaurant"), (r"grocery|supermarket|specialty_foods|produce|butcher|fishmonger|cheese|imported_food|health_food_store|farmers_market", "shop", "supermarket"),
    (r"convenience", "shop", "convenience"), (r"liquor", "shop", "alcohol"), (r"smoke|vape|tobacco", "shop", "e-cigarette"), (r"cannabis_disp", "shop", "cannabis"), (r"shoe_store", "shop", "shoes"), (r"jewel", "shop", "jewelry"),
    (r"second_hand|antique|auction", "shop", "second_hand"), (r"clothing|bridal|lingerie|sportswear|boutique|formal|swimwear|hat_store|leather|luggage|uniform|costume|dancewear|maternity|accessories|sewing_and", "shop", "clothes"),
    (r"department|warehouse_club|outlet", "shop", "department_store"), (r"discount", "shop", "variety_store"), (r"florist|flowers", "shop", "florist"), (r"pet_store|pet_groom|bird_store", "shop", "pet"), (r"veterin", "amenity", "veterinary"),
    (r"auto_parts|tire|auto_|automotive|oil_change|brake|transmission|windshield|car_window|car_stereo|motorcycle_repair|truck_repair", "shop", "car_repair"), (r"car_wash", "amenity", "car_wash"), (r"dealer", "shop", "car"),
    (r"mattress|furniture|carpet|floor|rug|lighting|linen|home_goods|home_decor|kitchen|window_treat|countertop", "shop", "furniture"), (r"paint_store", "shop", "paint"), (r"hardware|building_supply|home_improvement|lumber|electrical_supply|key_and_lock", "shop", "hardware"),
    (r"mobile_phone", "shop", "mobile_phone"), (r"electronics|computer|appliance|camera|it_service", "shop", "electronics"), (r"video_game|toy|hobby|comic|arcade|escape_room", "shop", "games"), (r"book|stationery|office_supply", "shop", "books"),
    (r"musical|music_and_dvd|music_school", "shop", "music"), (r"sporting|bike_store|outdoor_store|hunting", "shop", "sports"), (r"gift|party_supply|art_supply|crafts|fabric|art_gallery", "shop", "gift"), (r"pawn", "shop", "pawnbroker"),
    (r"nursery_and|garden", "shop", "garden_centre"), (r"eyewear|optometry|sunglasses", "shop", "optician"), (r"hearing|audiology", "shop", "hearing_aids"), (r"medical_supply|orthotics", "shop", "medical_supply"), (r"vitamin", "shop", "nutrition_supplements"),
    (r"hair|barber", "shop", "hairdresser"), (r"nail|beauty|spa$|skin|tanning|waxing|cosmetic(s|_)|makeup|laser", "shop", "beauty"), (r"tattoo|piercing", "shop", "tattoo"), (r"massage", "shop", "massage"),
    (r"dent|orthodon", "amenity", "dentist"), (r"chiroprac|physical_therapy|naturo|acupunct", "healthcare", "physiotherapist"), (r"doctors_office|walk_in|family_practice|outpatient|podiatry", "amenity", "clinic"),
    (r"^bank|credit_union", "amenity", "bank"), (r"payday|money_transfer|installment", "shop", "money_lender"), (r"dry_clean|laundromat", "shop", "laundry"), (r"printing|sign_making|shipping", "shop", "copyshop"), (r"travel_agent|travel_service", "shop", "travel_agency"),
    (r"insurance_agency", "office", "insurance"), (r"accountant|tax_service", "office", "accountant"), (r"law", "office", "lawyer"), (r"real_estate_agent", "office", "estate_agent"), (r"^gym$|yoga|pilates|martial|boxing|fitness|dance_studio", "leisure", "fitness_centre"),
    (r"movie|theatre_venue", "amenity", "cinema"), (r"car_rental", "amenity", "car_rental"))]
SHOPS = {"food_and_drink", "shopping"}


def load(root, name, el, far=250):
    """New nodes; "street": worth a shop front of its own (food and shops, not an office or somebody's chair and scissors)."""
    p = f"{root}/citydata/{name}/overture/place.jsonl"
    if not os.path.exists(p): return []
    cell = lambda la, lo: (int(la * 400), int(lo * 300)); have = {}; why = Counter(); out = []
    def add(n, la, lo): have.setdefault(cell(la, lo), []).append((shops.flat(n), la, lo))
    for q in el:
        n = q.get("tags", {}).get("name")
        if not n: continue
        g = q if q["type"] == "node" else next((g for g in q.get("geometry", []) if g), None) or next((g for m in q.get("members", []) for g in m.get("geometry", []) if g), None)
        if g and "lat" in g: add(n, g["lat"], g["lon"])
    def known(n, la, lo):
        a = shops.flat(n); i, j = cell(la, lo)
        for k in range(i - 1, i + 2):
            for l in range(j - 1, j + 2):
                for b, x, z in have.get((k, l), ()):
                    if math.hypot((x - la) * 111000, (z - lo) * 81400) < far and (shops.near(a, b) or min(len(a), len(b)) > 3 and (a.startswith(b) or b.startswith(a))): return True
        return False
    L = []
    with open(p) as f:
        for l in f: q = json.loads(l); L.append((q["properties"], q["geometry"]["coordinates"], q["id"]))
    for t, (lo, la), i in sorted(L, key=lambda q: (-q[0]["confidence"], q[2])):
        n = (t.get("names") or {}).get("primary") or ""; h = (t.get("taxonomy") or {}).get("hierarchy") or []
        if t["confidence"] < SURE or t.get("operating_status") not in (None, "open"): why["doubtful or closed"] += 1; continue
        tag = next(((k, v) for r, k, v in KINDS if h and not NOT.search(h[-1]) and r.search(h[-1])), None)
        if tag and tag[0] != "amenity" and SELF.fullmatch(n): why["a person"] += 1; continue
        if not tag or not shops.latin(n) or n == "Unbranded": why["no shop"] += 1; continue
        if known(n, la, lo): why["known"] += 1; continue
        add(n, la, lo); a = (t.get("addresses") or [{}])[0].get("freeform") or ""; m = re.match(r"\s*[\d-]+[A-Za-z]?\s+(.+?)(?:\s+(?:unit|suite|#).*)?$", a, re.I)
        g = {tag[0]: tag[1], "name": n}
        if m: g["addr:street"] = long(m[1])
        b = ((t.get("brand") or {}).get("names") or {}).get("primary")
        if b: g["brand"] = b
        if h[-1].endswith("restaurant"): g["cuisine"] = h[-1].rsplit("_", 1)[0]
        out.append({"type": "node", "id": "o" + i, "lat": la, "lon": lo, "tags": g, "street": h[0] in SHOPS}); why["new"] += 1
    print("  Overture:", dict(why))
    return out


LONG = {"ST": "STREET", "RD": "ROAD", "AVE": "AVENUE", "AV": "AVENUE", "DR": "DRIVE", "BLVD": "BOULEVARD", "CRES": "CRESCENT", "PL": "PLACE", "CT": "COURT", "LN": "LANE", "PKWY": "PARKWAY", "N": "NORTH", "S": "SOUTH", "E": "EAST", "W": "WEST"}


def long(s): return " ".join(LONG.get(w.strip(".,").upper(), w.strip(",").upper()) for w in s.split())
