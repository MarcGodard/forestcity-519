exec(open('build/crossjob/inspect_places.py').read().split('for n in map')[0])
import glob
seen=set();isle={};node=collections.Counter()
for f in glob.glob('citydata/london-on/*.json'):
 for q in json.load(open(f)):
  if q['type']!='way' or q['id'] in seen:continue
  seen.add(q['id']);t=q.get('tags',{})
  if t.get('footway')=='traffic_island':
   p=[c.xy(g['lat'],g['lon']) for g in q['geometry']]
   isle[q['id']]=(p,q['nodes'])
  if t.get('footway')=='crossing' or t.get('cycleway')=='crossing': node.update([q['nodes'][0],q['nodes'][-1]])
print(collections.Counter((node[v[0]], node[v[-1]]) for p,v in isle.values()))
for key,(p,v) in isle.items():
 if node[v[0]]*node[v[-1]] and math.dist(p[0],p[-1])>4:
  i=min(range(len(places)),key=lambda i: math.dist(p[0],(places[i]['x'],places[i]['z'])))
  print(key,i+1,round(math.dist(p[0],p[-1]),1),[round(w) for w in p[0]])
