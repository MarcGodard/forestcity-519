import json,sys,math,collections
sys.path.insert(0,'tools')
from city_signs import Pack
c=Pack('london-on')
i,k=c.text
lines=[tuple(map(float,l[5:].split())) for l in c.head[i:i+k].decode().splitlines() if l.startswith('ramp=')]
places=json.load(open('build/cross/places.json'))
data=json.load(open('tools/cities/london-on.crossings.json'))
for n in map(int,sys.argv[1:]):
 q=places[n-1];x,z=q['x'],q['z']
 print(n,x,z,q['names'],q['nodes'])
 for s in data['places']:
  if math.hypot(s['x']-x,s['z']-z)<32:print([(a['to'],a['in'],a.get('cross')) for a in s['arms']],s.get('year'))
 for f,a,b,u,v in lines:
  if math.hypot((a+u)/2-x,(b+v)/2-z)<36: print(' ',int(f),'%5.1f %5.1f   %5.1f %5.1f'%(a-x,b-z,u-x,v-z),' len %4.1f bearing %3d'%(math.hypot(u-a,v-b),math.degrees(math.atan2(a+u-2*x,2*z-b-v))%360))
 if 'roads' in sys.argv[0]:
  for i,r in enumerate(c.roads):
   if set(r['ends']).intersection(q['nodes']):
    print(i,r['ends'],c.str[r['name']],r['f'],r['b'],round(r['hw'],2),' '.join('%.1f,%.1f'%(a-x,b-z) for a,b in r['p'] if math.hypot(a-x,b-z)<60))
