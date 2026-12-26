# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "scipy", "pillow"]
# ///
"""Looks for faults in the ground of a pack, a minute for the whole city, and draws it from above. After every bake that touched land, water or walls:

  uv run tools/city_ground.py cities/london-on.city all             grooves, ridges, holes, steps, and tiles that do not meet; worst places first, SHOW=50 for more
  uv run tools/city_ground.py cities/london-on.city x z half a.png  the ground there, half metres to each side: darker is deeper under the land, a line every 20 cm

Many a groove is a ditch and many a step a steep bank: what counts is whether a number grows, and what the longest ones look like. Numbers of 26 Dec 2026 in llm-wiki/banks.md."""
import sys,struct,zlib,os,math; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, city_signs as S
from scipy import ndimage as nd
P=sys.argv[1]; f=open(P,'rb'); m,v,n,z=struct.unpack('<4sIII',f.read(16)); h=zlib.decompress(f.read(z))
for o in range(len(h)-40):
    a,b=struct.unpack_from('<dd',h,o)
    if 42.5<a<43.5 and -82<b<-80.5: x0,z0,nx,nz=struct.unpack_from('<ffII',h,o+16); break
D=np.frombuffer(f.read(12*nx*nz),'<u4').reshape(-1,3)
sg=lambda a:np.where(a>32767,a.astype(int)-65536,a)
def layers(i,j):
    g=open(P,'rb'); q=D[j*nx+i]; g.seek(int(q[0])); d=g.read(int(q[1]))
    if not d: return []
    u=zlib.decompress(d); p=1; o=[]
    for _ in range(u[0]):
        k,nv,ni=struct.unpack_from('<BII',u,p); p+=9; vx=sg(S.steps(u,p,nv,2)); p+=2*nv; vz=sg(S.steps(u,p,nv,2)); p+=2*nv; d=None
        if k&128: d=sg(S.steps(u,p,nv,2)); p+=2*nv
        if k==15: p+=nv
        w=2 if nv<65536 else 4; ix=np.array(S.laced(u,p,ni,w)).reshape(-1,3); p+=ni*w; o.append((k&127,np.column_stack([vx/64,vz/64]),d,ix))
    return o
def raster(i,j,res):
    """class, dip in metres (nan: flat), how often covered"""
    N=int(256/res); K=np.full((N,N),255,np.uint8); H=np.zeros((N,N),np.float32); C=np.zeros((N,N),np.uint8); L=layers(i,j)
    for k,V,d,T in L:
        for t in T:
            q=V[t]; lo=np.maximum(np.floor(q.min(0)/res-.5).astype(int),0); hi=np.minimum(np.ceil(q.max(0)/res+.5).astype(int),N)
            if (hi<=lo).any(): continue
            X=(np.arange(lo[0],hi[0])+.5)*res; Y=(np.arange(lo[1],hi[1])+.5)*res; (ax,ay),(bx,by),(cx,cy)=q; A=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax)
            if A==0: continue
            u=((X[None]-ax)*(cy-ay)-(Y[:,None]-ay)*(cx-ax))/A; w=((bx-ax)*(Y[:,None]-ay)-(by-ay)*(X[None]-ax))/A; M=(u>=0)&(w>=0)&(u+w<=1)
            if not M.any(): continue
            s=(slice(lo[1],hi[1]),slice(lo[0],hi[0])); K[s][M]=k; C[s][M]+=1
            H[s][M]=(d[t[0]]+(d[t[1]]-d[t[0]])*u+(d[t[2]]-d[t[0]])*w)[M]/100 if d is not None else 0
    return K,H,C
import json
W=[q['line'] for q in json.load(open(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/tools/cities/london-on.json'))['quays']]
def sd(p,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1]; L=dx*dx+dy*dy or 1; t=max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/L)); return math.dist(p,(a[0]+t*dx,a[1]+t*dy))
def scan(ij):
    i,j=ij; L=layers(i,j)
    if not any(d is not None and k!=4 for k,V,d,T in L): return ij,[],None
    K,H,C=raster(i,j,.25); land=(K!=4)&(K!=255); G=np.where(land,H,np.nan); o=[]
    def wall(x,y): return min((sd((x,y),a,b) for q in W for a,b in zip(q,q[1:]) if abs(a[0]-x)<90 and abs(a[1]-y)<90),default=99)
    stepx=np.abs(np.diff(G,axis=1,append=np.nan))>.45; stepy=np.abs(np.diff(G,axis=0,append=np.nan))>.45
    for r in (2,4):  # deeper than both sides, half a metre or a metre away, in one of four directions
        for dx,dy in ((r,0),(0,r),(r,r),(r,-r)):
            a=np.roll(G,(dy,dx),(0,1)); b=np.roll(G,(-dy,-dx),(0,1)); q=(G-np.maximum(a,b)>.3)&land; q[:r]=q[-r:]=False; q[:,:r]=q[:,-r:]=False; o.append(q)
            q=(np.minimum(a,b)-G>.3)&land; q[:r]=q[-r:]=False; q[:,:r]=q[:,-r:]=False; o.append(q)
    slot=np.any(o[::2],0); ridge=np.any(o[1::2],0); hole=nd.binary_opening(K==255,np.ones((2,2))); R=[]
    for w,Q in (('slot',slot),('ridge',ridge),('hole',hole),('step',stepx|stepy)):
        l,n=nd.label(Q,np.ones((3,3)))
        for k,s in enumerate(nd.find_objects(l)):
            c=int((l[s]==k+1).sum())
            if c<8: continue
            y,x=np.argwhere(l==k+1)[c//2]
            if w=='step' and wall(x0+i*256+x*.25,z0+j*256+y*.25)<1: continue
            g=(s[0].stop-s[0].start,s[1].stop-s[1].start); R.append((w,round(x0+i*256+x*.25,1),round(z0+j*256+y*.25,1),c,round(max(g)*.25,1),int(K[y,x])))
    return ij,R,(G[:,0],G[:,-1],G[0],G[-1])
if __name__=='__main__':
    if sys.argv[2]=='all':
        from multiprocessing import Pool
        with Pool(int(os.environ.get('N',str(max(1,(os.cpu_count() or 4)-4))))) as p: A=list(p.imap_unordered(scan,[(i,j) for i in range(nx) for j in range(nz)],16)); R=[q for _,r,_ in A for q in r]
        E={ij:e for ij,_,e in A if e}
        for (i,j),e in E.items():
            for o,a,b in (((i+1,j),1,0),((i,j+1),3,2)):
                if o not in E: continue
                q=np.abs(e[a]-E[o][b])>.3; l,m=nd.label(q)
                for k,s_ in enumerate(nd.find_objects(l)):
                    c=s_[0].stop-s_[0].start
                    if c>=4: t=(s_[0].start+c//2)*.25; R.append(('seam',round(x0+o[0]*256,1),round(z0+j*256+t,1),c,c*.25,round(float(np.nanmax(np.abs(e[a]-E[o][b])[s_])),2)) if a==1 else ('seam',round(x0+i*256+t,1),round(z0+o[1]*256,1),c,c*.25,round(float(np.nanmax(np.abs(e[a]-E[o][b])[s_])),2)))
        for w in ('slot','ridge','hole','step','seam'):
            Q=sorted([q for q in R if q[0]==w],key=lambda q:-q[4]); print(w,len(Q),'over 5 m:',sum(q[4]>5 for q in Q),'over 15 m:',sum(q[4]>15 for q in Q)); [print(' ',*q) for q in Q[:int(os.environ.get('SHOW','25'))]]
        if len(sys.argv)>3: json.dump(R,open(sys.argv[3],'w'))
    else:
        from PIL import Image
        X,Z,r=map(float,sys.argv[2:5]); res=.125; A={}
        n=int(2*r/res); I=np.zeros((n,n,3),np.uint8); col={255:(255,0,255),4:(60,90,160),0:(120,120,120),1:(150,150,150)}; rng=np.random.RandomState(3)
        for i in range(int((X-r-x0)//256),int((X+r-x0)//256)+1):
            for j in range(int((Z-r-z0)//256),int((Z+r-z0)//256)+1):
                K,H,C=raster(i,j,res); c=np.array([col.get(k,tuple(80+rng.randint(0,90,3))) for k in range(256)]); rng=np.random.RandomState(3)
                J=c[K]*(1-.22*np.clip(H,0,4))[...,None]*np.where((H*5%1<.12)&(H>0),.75,1)[...,None]; J=np.clip(J,0,255).astype(np.uint8)
                ox=int((x0+i*256-X+r)/res); oy=int((z0+j*256-Z+r)/res); a,b=max(0,ox),max(0,oy); e,g=min(n,ox+2048),min(n,oy+2048)
                if e>a and g>b: I[b:g,a:e]=J[b-oy:g-oy,a-ox:e-ox]
        Image.fromarray(I).save(sys.argv[5])
