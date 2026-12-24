"""Opening hours of a pack: the weeks of its shops, read from opening_hours of OpenStreetMap (https://wiki.openstreetmap.org/wiki/Key:opening_hours).

What is not plain hours by weekday (sunrise, every second Saturday, "17:00+", a comment that takes something back) counts as unknown: the game never makes hours up.
A week in the pack is "Su;Mo;Tu;We;Th;Fr;Sa;PH", each day its spans in minutes since midnight, "540-1020,1080-1320". A span that ends after 1440 goes on into the next day, an empty
day is closed. PH, public holidays: "-" when nobody says, which means as on any other day. src/shopping.h reads it.

Alone it reads what stands in the arguments: python3 tools/city_hours.py "Mo-Fr 09:00-17:00; Sa,Su off"
"""
import re, struct, sys

DAYS = ["su", "mo", "tu", "we", "th", "fr", "sa", "ph"]
DAY = "(?:" + "|".join(DAYS) + ")"
TIME = r"\d{1,2}:\d\d\s*-\s*\d{1,2}:\d\d"
RULE = re.compile(rf"({DAY}(?:\s*[-,]\s*{DAY})*)?\s*(?:({TIME}(?:\s*,\s*{TIME})*)|(off|closed)(?:\s*\"[^\"]*\")?)\s*(,|$)\s*")


def days(s):
    o = set()
    for r in re.split(r"\s*,\s*", s):
        a, *b = [DAYS.index(d) for d in re.split(r"\s*-\s*", r)]
        if not b: o.add(a); continue
        if 7 in (a, b[0]) or len(b) > 1: return None
        o |= {(a + k) % 7 for k in range((b[0] - a) % 7 + 1)}
    return o


def spans(s):
    o = []
    for r in re.split(r"\s*,\s*", s):
        a, b = (int(h) * 60 + int(m) for h, m in (t.split(":") for t in re.split(r"\s*-\s*", r)))
        if a >= 1440 or a % 60 > 59 or b > 2880: return None
        if b <= a: b += 1440
        o.append((a, b))
    return o


def joined(l):
    o = []
    for a, b in sorted(l):
        if o and a <= o[-1][1]: o[-1] = (o[-1][0], max(b, o[-1][1]))
        else: o.append((a, b))
    return o


def week(text):
    """The week as the pack has it, or None."""
    s = text.strip().lower()
    if s == "24/7": s = "00:00-24:00"
    w = [[] for _ in range(7)] + [None]
    for part in (p.strip() for p in s.rstrip("; ").split(";")):
        i, fresh = 0, set()  # what a new part says of a day takes the place of what was said before; after a comma it is added
        while i < len(part) or not part:
            m = RULE.match(part, i)
            if not m: return None
            d = days(m[1]) if m[1] else set(range(7)); t = [] if m[3] else spans(m[2])
            if d is None or t is None: return None
            for k in d:
                w[k] = joined((w[k] if k in fresh else []) + t)
                fresh.add(k)
            i = m.end()
            if m[4] and i == len(part): return None
    if not any(w[:7]) or any(b - a > 1440 for d in w if d for a, b in d): return None
    return ";".join("-" if d is None else ",".join(f"{a}-{b}" for a, b in d) for d in w)


MAGIC = b"OPN1"


def block(l):
    """The last part of a tile, l: number of the week of each shop in its order, -1 unknown. Packs from before there were any do without."""
    k = [(n, w) for n, w in enumerate(l) if w >= 0]
    return MAGIC + struct.pack("<H", len(k)) + b"".join(struct.pack("<HH", *q) for q in k) if k else b""


def tail(u, e):
    """That part of an unpacked tile, somewhere behind e."""
    while (e := u.find(MAGIC, e)) >= 0:
        if len(u) - e >= 6 and len(u) - e == 6 + 4 * struct.unpack_from("<H", u, e + 4)[0]: return u[e:]
        e += 1
    return b""


def test():
    o = lambda s: week(s)
    assert o("24/7") == "0-1440;" * 7 + "-" == o("Mo-Su 00:00-00:00")
    assert o("Mo-Fr 09:00-17:00; Sa,Su off") == ";" + "540-1020;" * 5 + ";-"
    assert o("Mo-Th 11:30-15:00,16:30-21:00").split(";")[1] == "690-900,990-1260"
    assert o("Su-Th 10:30-28:00; Fr-Sa 10:30-29:30").split(";")[5] == "630-1770"
    assert o("Mo-Su 16:00-04:00; Tu off").split(";")[1:3] == ["960-1680", ""]
    assert o("Tu-Sa 17:00-22:00, Tu-Sa 11:30-14:30").split(";")[2] == "690-870,1020-1320"
    assert o("11:00-02:00, Sa-Su 09:00-02:00").split(";")[0] == "540-1560"
    assert o("We-Mo 11:00-22:00").split(";")[2] == ""
    assert o("Mo-Fr 08:00-17:30; Sa-Su,PH off").endswith(";;") and o("PH 08:00-16:00; Mo 09:00-10:00").endswith("480-960")
    assert o('Mo - Fr 08:00-21:00, Sa  08:00-15:00; Su closed "unless asked"').split(";")[6] == "480-900"
    for s in ("Off", "Tu-Su", "Tu-Sa 17:00+", "sunrise-sunset", "Sa[2,4] 09:00-14:00", "same as the mall", 'Mo-Sa 11:00-22:00; "early on Sunday"', "11:00-23:00, Su 17:00-13:00", "Mo 09:00-17:00; Dec 25 off", ""): assert o(s) is None, s


if __name__ == "__main__":
    test()
    for a in sys.argv[1:]: print(a, "=", week(a))
