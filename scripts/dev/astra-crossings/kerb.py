exec(open('build/crossjob/inspect_places.py').read().split('for n in map')[0])
x,z=3066.5,361.3
for t,l in json.load(open('citydata/london-on/open/road.json')):
 p=[(a-x,b-z) for a,b in (c.xy(*pt) for pt in l)]
 near=[q for q in p if -55<q[0]<25 and abs(q[1])<28]
 if near:print(len(p),len(near),' '.join('%.1f,%.1f'%q for q in near))
