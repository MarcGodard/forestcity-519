exec(open("build/crossjob/inspect_places.py").read().split("for n in map")[0])
tracks=[]
for l in c.head[i:i+k].decode().splitlines():
 if not l.startswith("path=0|"):continue
 _,name,p=l.split('|',2)
 a=b=0; path=[]
 it=iter(map(int,p.split()))
 for u,v in zip(it,it):a+=u;b+=v;path.append((a,b))
 tracks.append(path)
for n in map(int,sys.argv[1:]):
 s=places[n-1];x,z=s['x'],s['z'];print(n,s['names'])
 for path in tracks:
  if any(math.dist((x,z),v)<29 for v in path): print(' '.join('%.1f,%.1f'%(a-x,b-z) for a,b in path if math.dist((x,z),(a,b))<40))
