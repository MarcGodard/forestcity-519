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


if __name__ == "__main__":
    for k, v in lines().items():
        print(f"{k:12} {len(v):3} lines {sum(map(len, v)):5} characters")
