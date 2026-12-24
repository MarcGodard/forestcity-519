#!/usr/bin/env python3
"""Print what a city pack holds: name, size, start, points of interest. Usage: tools/city_info.py cities/london-on.city"""
import struct, sys, zlib
f = open(sys.argv[1], "rb"); m, v, n, z = struct.unpack("<4sIII", f.read(16)); h = zlib.decompress(f.read(z)); p = 0
def st():
    global p
    k = struct.unpack_from("<H", h, p)[0]; p += 2 + k; return h[p - k:p].decode()
def g(fmt):
    global p
    r = struct.unpack_from("<" + fmt, h, p); p += struct.calcsize("<" + fmt); return r
print(st(), "|", st(), "|", st()); p += 4 + struct.unpack_from("<I", h, p)[0]
L = [st() for _ in range(g("H")[0])]; T = [g("Hfffff") for _ in range(g("H")[0])]; print(len(L) - 1, "looks,", len(T), "things standing free")
la, lo, x0, z0, nx, nz, sx, sz = g("ddffIIff"); print(f"{nx * .256:.1f} x {nz * .256:.1f} km, start {sx:.0f} {sz:.0f}")
S = [st() for _ in range(g("I")[0])]
N = g("I")[0]; p += 21 * N; R = g("I")[0]
for _ in range(R): p += 6 + 20; k = g("H")[0]; p += 12 * k
print(N, "junctions,", R, "roads")
for _ in range(g("I")[0]): a, x, y = g("Hff")
K = "- fuel hospital police school fire skate stop shelter pole".split()
for _ in range(g("I")[0]):
    k, a, x, y = g("BHff")
    if k not in (4, 7, 8, 9): print(f"{K[k] if k < len(K) else k:9}{x:8.0f}{y:8.0f}  {S[a]}")
