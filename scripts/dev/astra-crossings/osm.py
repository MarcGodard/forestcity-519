exec(open('build/crossjob/inspect_places.py').read().split('for n in map')[0])
import glob
qv={}
for f in glob.glob('citydata/london-on/*.json'):
 for q in json.load(open(f)):
  t=q.get('tags',{})
  if t.get('highway')=='crossing' or t.get('footway')=='crossing':qv[q['id']]=q
for n in map(int,sys.argv[1:]):
 s=places[n-1];x,z=s['x'],s['z']
 print(n,s['names'])
 for q in qv.values():
  t=q['tags'];p=[c.xy(g['lat'],g['lon']) for g in q.get('geometry',[q])]
  if math.dist((x,z),p[0])<38:print(q['type'],q['id'],t.get('crossing'),t.get('crossing:markings'),t.get('tactile_paving'),' '.join('%.1f,%.1f'%(a-x,b-z) for a,b in p))
