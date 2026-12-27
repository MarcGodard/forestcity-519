exec(open('build/crossjob/inspect_places.py').read().split('for n in map')[0])
ends=collections.defaultdict(list)
for i,r in enumerate(c.roads):
 for n in r['ends']:ends[n].append(i)
for i,r in enumerate(c.roads):
 a,b=r['ends']
 if r['b'] or r['rank']<2 or r['rank']>5 or len(ends[b])!=3 or math.dist(c.nodes[a],c.nodes[b])>95:continue
 main=[j for j in ends[b] if c.roads[j]['b']&7]
 if len(main)!=2:continue
 u,v=(c.roads[j] for j in main)
 if u['name']!=v['name']:continue
 def heading(q): 
  p=q['p'] if q['ends'][0]==b else q['p'][::-1]
  x,z=next((t for t in p if math.dist(p[0],t)>=20),p[-1])
  return math.degrees(math.atan2(z-p[0][1],x-p[0][0]))
 def ang(q):return abs((heading(q)-heading(r)+180)%360-180)
 if min(ang(u),ang(v))>42:continue
 print(i,c.str[r['name']],r['f']&7,round(r['hw'],1),'into',c.str[u['name']],round(min(ang(u),ang(v))),[round(v) for v in c.nodes[a]],[round(v) for v in c.nodes[b]], 'via',main)
