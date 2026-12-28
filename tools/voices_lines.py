#!/usr/bin/env python3
"""The lines people say in the street, out of src/street_talk.inc: {list: [text, ...]} without the marks for cold and warm days."""
import os, re

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def lines(marks=False):
    s = open(f"{HERE}/src/street_talk.inc").read()
    s = "\n".join(l for l in s.split("\n") if not l.strip().startswith("//"))
    out = {}
    for name, body in re.findall(r"^HERE\((L_\w+),(.*?)\)$", s, re.S | re.M):
        out[name] = [t.encode().decode("unicode_escape").lstrip("" if marks else "*+") for t in re.findall(r'"((?:[^"\\]|\\.)*)"', body)]
    return out


def moods():
    """{mood: [text, ...]} of the lines that depend on karma, without those of the lists above."""
    s = open(f"{HERE}/src/street_talk.inc").read()
    known, out = {t for l in lines().values() for t in l}, {}
    for mood, body in re.findall(r'^MOOD\(L_\w+, (\w+), (".*?)\)$', s, re.S | re.M):
        for t in re.findall(r'"((?:[^"\\]|\\.)*)"', body):
            t = t.encode().decode("unicode_escape")
            if t not in known:
                known.add(t)
                out.setdefault(mood, []).append(t)
    return out


if __name__ == "__main__":
    for k, v in lines().items():
        print(f"{k:12} {len(v):3} lines {sum(map(len, v)):5} characters")
    for k, v in moods().items():
        print(f"{k:12} {len(v):3} lines {sum(map(len, v)):5} characters")
