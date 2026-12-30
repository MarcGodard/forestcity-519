#!/usr/bin/env python3
"""Follow bus and bicycle lanes. Without a trace, compare the raw pack.
With streets=4, intersect each stripe with the triangles laid on the road.

    GRIDLOCK_SAVES=saves GRIDLOCK_SHOTS=shots.txt ./forest-city london-on
    python3 tools/city_lane_check.py cities/london-on.city build/check [saves/lanes.txt]

Use "play - 320 200 13 1 0 147 -20 1 1 0:streets=4" in shots.txt.
gaps.csv lists component interruptions, including legitimate breaks at signals.
segments.csv lists the measured intervals in travel order. For tracks the
survey limits are in road order. Follow the mapped path beyond them when it
continues. A clear path over a corner can be shorter than the road.
"""
import bisect, csv, math, struct, sys, zlib
from collections import Counter, defaultdict
from pathlib import Path
from city_aerial import Pack, length


def text(pack):
    with open(pack, 'rb') as f:
        n = struct.unpack('<4sIII', f.read(16))[-1]
        h = zlib.decompress(f.read(n))
    i = 0
    for _ in range(3): i += 2 + struct.unpack_from('<H', h, i)[0]
    return h[i+4:i+4+struct.unpack_from('<I', h, i)[0]].decode().splitlines()


def unit(x, z):
    l = math.hypot(x, z) or 1
    return x / l, z / l


def heading(r, e):
    p = r['p'] if not e else r['p'][::-1]
    a, b = p[0], next((q for q in p[1:] if math.dist(q, p[0]) >= 4), p[-1])
    return unit(b[0] - a[0], b[1] - a[1])


def runs(P, rows):
    # Keys follow the side. The left edge of a one way road runs backwards.
    bus = {}
    for row in rows:
        if row.startswith('bikes='):
            for s in row[6:].split(';'):
                if s:
                    i, side, kind, a, b, o, w = map(float, s.split())
                    yield int(i), int(side) % 2, int(kind), a, b, o, w
        elif row.startswith('arrows='):
            for s in row[7:].split(';'):
                if not s or 'B' not in s or '-' in s.split()[-1]: continue
                x, z, deg, letters = s.split()
                u = math.sin(math.radians(float(deg))), -math.cos(math.radians(float(deg)))
                best = 32
                for i, r in enumerate(P.road):
                    for d, lanes in enumerate((r['f'], r['b'])):
                        if not lanes or r['L'] <= 12: continue
                        a = r['p'][0 if d else -1]
                        gap = math.dist(a, (float(x), float(z)))
                        if gap >= best or gap > 2 and set(letters) <= set('BT'): continue
                        v = heading(r, 1 - d)
                        if u[0]*v[0] + u[1]*v[1] < -.85: best, key = gap, (i, d)
                if best < 32: bus[key] = letters
    for (i, d), letters in bus.items():
        r = P.road[i]
        if len(letters) != (r['b'] if d else r['f']): continue
        w = min(3.5, (2*r['hw'] - abs(r['mid']) - .5*bool(r['b'])) / (r['f'] + r['b']))
        for j, c in enumerate(letters):
            if c == 'B':
                side = int(d or not j and not r['b'])
                o = w*(j + .5 - len(letters)*.5) if not r['b'] else abs(r['mid'])*.5 + w*(j + .5 + (r['b']-r['f'])*(.5 if not d else -.5)) + .1
                yield i, side, 0, 0, r['L'], abs(o), w - .18


def route(P, i, d):
    seen = {i}
    s = 0
    while s <= 60:
        r = P.road[i]
        n = r['n0' if d else 'n1']
        u = heading(r, 1 - d)
        best = -1
        for j, e in P.ends[n]:
            if j in seen: continue
            q = P.road[j]
            v = heading(q, e)
            straight = -u[0]*v[0] - u[1]*v[1]
            same = r['name'] == q['name']
            if straight < (.45 if same else .85) or q['flags'] & 16: continue
            score = straight + .25*same + .05*(r['rank'] == q['rank'])
            if score > best: best, nxt = score, (j, e)
        if best < 0: break
        i, d = nxt
        yield i, d, n
        seen.add(i)
        s += P.road[i]['L']


def nearby(rows):
    # Spatial index of paved cycle paths and marked walks, including crossings.
    grid = defaultdict(list)
    for row in rows:
        if row.startswith('path=0|'):
            values = iter(map(int, row.split('|', 2)[2].split()))
            points = []
            x = z = 0
            for dx, dz in zip(values, values):
                x += dx
                z += dz
                points.append((x, z))
            tag = 'path'
        elif row.startswith('ramp='):
            flags, x, z, X, Z = map(float, row[5:].split())
            if not int(flags) & 1: continue
            points = [(x, z), (X, Z)]
            tag = 'walk'
        else: continue
        for (x, z), (X, Z) in zip(points, points[1:]):
            dx, dz = X-x, Z-z
            if not dx and not dz: continue
            for i in range(math.floor((min(x, X)-12)/30), math.floor((max(x, X)+12)/30)+1):
                for j in range(math.floor((min(z, Z)-12)/30), math.floor((max(z, Z)+12)/30)+1):
                    grid[tag, i, j].append((x, z, dx, dz))
    return grid


def track(grid, r, d, o, w):
    # Intersect cross sections with the actual mapped paths. The bikes= row
    # is a median setback for the road, not a polyline to draw.
    stations, found = [], []
    start = 0
    for (x, z), (X, Z) in zip(r['p'], r['p'][1:]):
        length = math.hypot(X-x, Z-z)
        if length < .001: continue
        u, v = (X-x)/length, (Z-z)/length
        n = math.ceil(length)
        for k in range(n+1):
            if k == 0 and stations: continue
            s = length*k/n
            p, q = x+s*u, z+s*v
            a, b = p-v*o, q+u*o
            choices = []
            for A, B, dx, dz in grid['path', math.floor(a/30), math.floor(b/30)]:
                along = dx*u + dz*v
                if abs(along) < .5*math.hypot(dx, dz): continue
                t = ((p-A)*u + (q-B)*v)/along
                if not -.001 <= t <= 1.001: continue
                off = (B+t*dz-q)*u - (A+t*dx-p)*v
                if off*(1-2*d) > r['hw']-3 and abs(off-o) < 9:
                    choices.append(off)
            stations.append((start+s, p, q, -v, u, min(choices, key=lambda a:abs(o-a)) if choices else o, w, 0))
            if choices: found.append((start+s, start+s))
        start += length
    return stations, merge(found, 1.6)


def across(grid, p, q):
    x, z = p[1:3]
    dx, dz = q[1]-x, q[2]-z
    for i in range(math.floor(min(x, x+dx)/30), math.floor(max(x, x+dx)/30)+1):
        for j in range(math.floor(min(z, z+dz)/30), math.floor(max(z, z+dz)/30)+1):
            for a, b, u, v in grid['walk', i, j]:
                det = dx*v-dz*u
                if abs(det) < .01: continue
                t = ((a-x)*v-(b-z)*u)/det
                s = ((a-x)*dz-(b-z)*dx)/det
                if -.1 < t < 1.1 and -.1 < s < 1.1: return True
    return False


def connected(grid, p, q, gap):
    # At a bend two normals can cut the very same mapped path metres apart.
    # Follow only segments with a common endpoint inside a local corridor.
    a, b = p[1:3], q[1:3]
    reach = max(6., gap + 3.)
    if math.dist(a, b) > reach: return False
    u, v = unit(b[0]-a[0], b[1]-a[1])
    def near(t, edge):
        x,z,dx,dz = edge
        f = max(0., min(1., ((t[0]-x)*dx + (t[1]-z)*dz)/(dx*dx+dz*dz)))
        return math.hypot(t[0]-x-f*dx, t[1]-z-f*dz) < .1
    todo = [edge for edge in grid['path', math.floor(a[0]/30), math.floor(a[1]/30)] if near(a,edge)]
    seen = set()
    while todo:
        edge = todo.pop()
        if edge in seen: continue
        if near(b, edge): return True
        seen.add(edge)
        x,z,dx,dz = edge
        for x,z in ((x,z), (x+dx,z+dz)):
            if math.dist((x,z),a) + math.dist((x,z),b) > reach + 4: continue
            if abs((x-a[0])*v - (z-a[1])*u) > 4: continue
            for r,s,h,k in grid['path', math.floor(x/30), math.floor(z/30)]:
                if (x,z) in ((r,s),(r+h,s+k)): todo.append((r,s,h,k))
    return False


def crossride(rides, a, b):
    x,z = a[1:3]
    u,v = unit(b[1]-x, b[2]-z)
    for r,s,h,k in rides:
        if abs(u*h + v*k) < .9: continue
        if math.hypot((x+b[1])*.5-r, (z+b[2])*.5-s) < 6: return True
    return False


def trace_rows(trace, rides=None, red=None):
    # A section is (distance along road, x, z, right x, right z, offset, width, buffer).
    shapes, ends, mesh, posts = {}, {}, defaultdict(list), defaultdict(list)
    costs, links = [], Counter()
    with open(trace) as f:
        for line in f:
            tag, i, *a = line.split()
            i = int(i)
            if tag == 'E':
                ends[i] = list(map(float, a))
            elif tag == 'L':
                d, k = map(int, a[:2])
                v = list(map(float, a[2:]))
                shapes[i, d, 'bus' if not k else 'bike'] = k, [v[j:j+8] for j in range(0,len(v),8)]
            elif tag == 'V' and red is not None:
                d, start, end = map(int, a)
                red[i, d].append((start, end))
            elif tag == 'T':
                mesh[i, a[0]].append(tuple(map(float, a[1:])))
            elif tag == 'P':
                posts[i].append(tuple(map(float, a)))
            elif tag == 'C':
                costs.append(list(map(int, a)))
            elif tag == 'W' and rides is not None:
                x,z,X,Z = map(float,a)
                u,v = unit(X-x,Z-z)
                offset = i * (2.55 if abs(i) == 1 else .01)
                rides.append(((x+X)*.5-offset*v, (z+Z)*.5+offset*u, u, v))
            elif tag == 'R':
                links.update(a)
    if costs: print('tiles, vertices, indices, props, near tile bytes', len(costs), *map(sum, zip(*costs)))
    print('traffic', dict(links))
    return shapes, ends, mesh, posts


def edges(shape, component, sign):
    for s, x, z, nx, nz, o, w, gap in shape:
        off = o
        if component == 'border': off -= sign*(w*.5 + .09)
        if component == 'line': off -= sign*(w*.5 + gap)
        if component == 'buffer': off -= sign*w*.5
        if component in ('posts', 'hatch'): off -= sign*(w + gap)*.5
        # Bus widths are measured in the road's mitered cross section.
        width = w * math.hypot(nx,nz) if component in ('border','red') else w
        yield s, x + off*nx, z + off*nz, off*sign, width


def visible(points, faces):
    # Clip each straight stretch by the three half planes of each triangle.
    bins = defaultdict(list)
    def cells(x, z, X, Z):
        for u in range(int(min(x,X)//10), int(max(x,X)//10)+1):
            for v in range(int(min(z,Z)//10), int(max(z,Z)//10)+1):
                yield u, v
    for t in faces:
        for c in cells(min(t[::2]), min(t[1::2]), max(t[::2]), max(t[1::2])): bins[c].append(t)
    for a, b in zip(points, points[1:]):
        s, x, z = a[:3]
        end, X, Z = b[:3]
        dx, dz = X-x, Z-z
        for t in {t for c in cells(x,z,X,Z) for t in bins[c]}:
            l, h = 0., 1.
            for j in (0, 2, 4):
                u, v = t[j-2], t[j-1]
                ex, ez = t[j]-u, t[j+1]-v
                # Faces point up, clockwise in x,z.
                p = ez*(x-u) - ex*(z-v)
                q = ez*dx - ex*dz
                if q > 1e-8: l = max(l, -p/q)
                elif q < -1e-8: h = min(h, -p/q)
                elif p < 0: h = -1
                if h <= l: break
            if h > l: yield s+l*(end-s), s+h*(end-s)


def pins(points, posts):
    for px, pz in posts:
        for a, b in zip(points, points[1:]):
            s, x, z = a[:3]
            end, X, Z = b[:3]
            dx, dz = X-x, Z-z
            t = min(1, max(0, ((px-x)*dx+(pz-z)*dz)/max(.0001, dx*dx+dz*dz)))
            if math.hypot(px-x-dx*t,pz-z-dz*t) < .25:
                at = s+t*(end-s)
                yield at, at
                break


def merge(intervals, slack):
    out = []
    for l,h in sorted(intervals):
        if out and l <= out[-1][1] + slack: out[-1][1] = max(out[-1][1],h)
        else: out.append([l,h])
    return out


def at(points, x):
    k = min(len(points)-1, max(1, bisect.bisect_left(points,(x,))))
    a,b = points[k-1:k+1]
    t = max(0,min(1,(x-a[0])/max(.0001,b[0]-a[0])))
    return [u+(v-u)*t for u,v in zip(a,b)]


def check(path, output, trace=None):
    P = Pack(path)
    for r in P.road: r['L'] = length(r['p'])
    output.mkdir(exist_ok=True, parents=True)
    source = text(path)
    data = list(runs(P, source))
    grid = nearby(source)
    spans, survey = {}, {}
    raw = {(i,d,'bus' if not k else 'track' if k == 4 else 'bike'):k for i,d,k,*_ in data}
    rides, red = [], defaultdict(list)
    shapes, ends, mesh, posts = trace_rows(trace, rides, red) if trace else ({},{},{},{})
    for i,d,k,a,b,o,w in data:
        if trace and k != 4: continue
        r = P.road[i]
        if k == 4:
            shape, spans[i,d] = track(grid, r, d, o*(1-2*d), w)
            survey[i,d] = a,b
            shapes[i,d,'track'] = k,shape
            continue
        gap = {2:.6,3:.5}.get(k&7,0)
        u,v = heading(r,0)
        y,z = heading(r,1)
        shape = [(0,*r['p'][0],-v,u,o*(1-2*d),w,gap),(r['L'],*r['p'][-1],z,-y,o*(1-2*d),w,gap)]
        shapes[i,d,'bus' if not k else 'track' if k==4 else 'bike'] = k,shape
    paint, missing = {},Counter()
    slack = dict(track=1.6,border=2.05,line=2.05,buffer=2.05,posts=6.5,hatch=4.5)
    total = Counter()
    for (i,d,kind),(k,shape) in shapes.items():
        parts = ['red','border'] if not k else ['track'] if k==4 else ['line']
        if k&8: parts.append('green')
        if k&7 in (2,3): parts += ['buffer', 'hatch' if k&7==2 else 'posts']
        for part in parts:
            pts = list(edges(shape,part,-1 if d else 1))
            total[part]+=1
            if part=='track': iv = spans[i,d]
            elif not trace: iv = [(0,P.road[i]['L'])]
            elif part=='posts': iv = pins(pts, posts[i])
            elif part=='border': iv = visible(pts, mesh[i,'white'] + mesh[i,'yellow'])
            else: iv = visible(pts, mesh[i, part if part in ('green','red') else 'white'])
            pieces = merge(iv, slack.get(part,.05))
            # A transverse stripe or stop bar can intersect the test line.
            if part in ('line','border','buffer') and len(pieces)>1:
                pieces = [(a,b) for a,b in pieces if b-a >= .22]
            if not pieces: missing[part]+=1
            if d == 1: pieces = [(shape[-1][0]-b,shape[-1][0]-a) for a,b in reversed(pieces)]
            paint[i,d,part] = kind,pts,pieces
    print('segments by feature',dict(total),'empty',dict(missing))
    rows = []
    def add(i,d,part,j,e,span,between,nodes,why=''):
        r,q = P.road[i],P.road[j]
        a,b = span
        gap = r['L'] - a + sum(P.road[t]['L'] for t,_ in between) + b if i!=j else b-a
        A,B = paint[i,d,part][1],paint[j,e,part][1]
        # Side 2 runs forward beside the median, side 1 in reverse.
        p = at(A,r['L']-a if d == 1 else a)
        y = at(B,q['L']-b if e == 1 else b)
        off = abs(p[3]-y[3])
        width = abs(p[4]-y[4])
        if i != j and not between and gap <= slack.get(part,.07) and part != 'track':
            # Compare both profiles at the joint, even if a dash ends before it.
            left, right = A[0 if d == 1 else -1], B[-1 if e == 1 else 0]
            off = math.dist(left[1:3], right[1:3])
            width = abs(left[4]-right[4])
        gap = max(0., gap)
        if gap <= slack.get(part,.07) and off <= .4 and width <= .025: return
        if gap > 60.1 and (between or i==j) and off <= .4 and width <= .025: return
        if part == 'track' and width <= .025 and connected(grid, p, y, gap): return
        if part == 'green' and crossride(rides, p, y): why = 'green crossride'
        cross = {P.road[t]['name'] for n in nodes for t,_ in P.ends[n]} - {r['name'], q['name'],''}
        signal = any(P.node[n]['signal'] & 1 for n in nodes)
        bar = any(ends.get(t,[0]*8)[4+side] for t,side in [(i,int(d != 1)),(j,int(e == 1))]) if nodes else False
        kind = paint[i,d,part][0]
        skipped = [(t,s) for t,s in between if (t,s,kind) not in shapes]
        changes = len({(v['f'],v['b']) for v in [r,q]+[P.road[t] for t,_ in between]})>1
        if part == 'red' and i == j and min(abs(gap-1), abs(gap-3)) < .03:
            why = 'red blocks'
        if part == 'red' and (red[i,d] or red[j,e]):
            def bare(key,s):
                road = P.road[key[0]]
                if key[1] == 1 and not road['b']: s = road['L'] - s
                return red[key] and not any(0 <= start <= s and (end < 0 or s <= end) for start,end in red[key])
            # The last space of a run of blocks may adjoin a bare interval.
            before, after = (r['L'] - a, b) if i != j else (gap, gap)
            if ((before > .15 and bare((i,d),a + min(2.,before*.5))) or
                    (after > .15 and bare((j,e),b - min(2.,after*.5)))):
                why = 'surveyed red limit'
        if why=='crosswalk or asphalt':
            why = 'crosswalk' if across(grid,p,y) else 'asphalt or taper'
        if not why and trace and kind=='bike' and i!=j and not between and not signal and not bar:
            # Two branches can both be called the same street.
            if ends[i][d] != 2*j+e and len(P.ends[nodes[0]])>2:
                why = 'fork'
        if not why:
            if signal: why = 'signal'
            elif bar: why = 'stop bar'
            elif skipped:
                if any((t,s,kind) in raw for t,s in skipped): why = 'discarded in game'
                elif kind=='bus': why = 'bus row absent'
                elif any(P.road[t]['turn'][s] & 12 for t,s in skipped): why = 'turn lane'
                else: why = 'survey match absent'
            elif between: why = 'empty or different treatment'
            elif gap > slack.get(part,.07):
                if part in ('posts','hatch'): why = 'spacing or access'
                elif part=='track': why = 'path coverage'
                elif across(grid,p,y): why = 'crosswalk'
                elif cross: why = 'side street'
                else: why = 'trim or asphalt'
            elif part=='track' and width>.025: why = 'track width'
            elif changes: why = 'lane count'
            elif off>.4: why = 'side step'
            else: why = 'width change'
        rows.append([part,r['name'],' / '.join(sorted(cross)),round((p[1]+y[1])*.5,2),round((p[2]+y[2])*.5,2),round(gap,2),round(off,2),round(width,2),why,i,d,j,e,' '.join(str(t) for t,_ in between),int(signal),int(changes)])
    for (i,d,part),(kind,pts,iv) in paint.items():
        if not iv: continue
        for a,b in zip(iv,iv[1:]):
            add(i,d,part,i,d,(a[1],b[0]),[],[],'path coverage' if part=='track' else 'access' if part in ('posts','hatch') else 'crosswalk or asphalt')
        between, nodes = [],[]
        for j,e,n in route(P,i,int(d == 1)):
            if d == 2:
                if e: break
                e = 2
            nodes.append(n)
            if (j,e,part) in paint and paint[j,e,part][2]:
                add(i,d,part,j,e,(iv[-1][1],paint[j,e,part][2][0][0]),between,nodes)
                break
            between.append((j,e))
    with open(output/'gaps.csv','w') as f:
        w = csv.writer(f)
        w.writerow('part street cross x z gap_m side_m width_m reason road side next side2 skipped signal count_change'.split())
        w.writerows(sorted(rows))
    with open(output/'segments.csv','w') as f:
        w = csv.writer(f)
        w.writerow('part street road side length intervals survey_start survey_end'.split())
        for (i,d,part),(_,_,iv) in sorted(paint.items()):
            w.writerow([part,P.road[i]['name'],i,d,round(P.road[i]['L'],2),' '.join('%.2f/%.2f'%tuple(t) for t in iv),*(survey[i,d] if part=='track' else ('',''))])
    for reason,n in Counter(row[8] for row in rows).most_common():
        print(reason,n,dict(Counter(row[0] for row in rows if row[8]==reason)))
    for row in sorted(rows):
        if row[0]=='red': print(*row)
    print(output, len(rows), 'items')


if __name__ == '__main__':
    check(sys.argv[1],Path(sys.argv[2]),*sys.argv[3:])
