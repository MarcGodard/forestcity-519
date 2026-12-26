#!/usr/bin/env python3
"""Turns the packed people into source: embed.py people.bin src/people_data.inc"""
import base64, struct, sys
d = open(sys.argv[1], "rb").read()
z = base64.b64encode(d[4:]).decode()
with open(sys.argv[2], "w") as o:
    o.write("// Written by tools/people, not by hand. Sources and licences: README.\n")
    o.write(f"static const Packed PEOPLE_PACK{{{struct.unpack('<I', d[:4])[0]}, {len(z)},\n")
    o.write("\n".join('"' + z[i : i + 150] + '"' for i in range(0, len(z), 150)) + "};\n")
print(len(z))
