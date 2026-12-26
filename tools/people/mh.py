import numpy as np, os, functools
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
T=R+'/data/targets/'
def obj(p):
    V=[];VT=[];F=[];FT=[];G=[];g=''
    for l in open(p,errors='replace'):
        s=l.split()
        if not s: continue
        if s[0]=='v': V.append([float(x) for x in s[1:4]])
        elif s[0]=='vt': VT.append([float(x) for x in s[1:3]])
        elif s[0]=='g': g=s[1]
        elif s[0]=='f':
            q=[c.split('/') for c in s[1:]]
            F.append([int(c[0])-1 for c in q]);FT.append([int(c[1])-1 if len(c)>1 and c[1] else 0 for c in q]);G.append(g)
    return np.array(V),np.array(VT),F,FT,G
@functools.lru_cache(None)
def base(): return obj(R+'/data/3dobjs/base.obj')
@functools.lru_cache(None)
def target(n):
    p=T+n+'.target'
    I=[];D=[]
    for l in open(p):
        if l[0]=='#' or not l.strip(): continue
        s=l.split();I.append(int(s[0]));D.append([float(x) for x in s[1:4]])
    return np.array(I,int),np.array(D).reshape(-1,3)
def macro(fem,old,mus,wei,race):  # fem 0..1, old 0 (25) .. 1 (90), race dict; adults only: no other ages are even on disk
    w={}
    m={'minmuscle':max(0,1-2*mus),'maxmuscle':max(0,2*mus-1)};m['averagemuscle']=1-sum(m.values())
    g={'minweight':max(0,1-2*wei),'maxweight':max(0,2*wei-1)};g['averageweight']=1-sum(g.values())
    for G,gw in (('female',fem),('male',1-fem)):
        for A,aw in (('young',1-old),('old',old)):
            for r,rw in race.items(): w[f'macrodetails/{r}-{G}-{A}']=gw*aw*rw
            for M,mw in m.items():
                for Wn,ww in g.items(): w[f'macrodetails/universal-{G}-{A}-{M}-{Wn}']=gw*aw*mw*ww
    return w
def shape(w):
    V=base()[0].copy()
    for n,k in w.items():
        if abs(k)<1e-6: continue
        i,d=target(n); V[i]+=d*k
    return plain(V)
@functools.lru_cache(None)
def soft_():  # the chest ends in a plain round form: these corners and what is round them are evened out
    s=set(target('breast/nipple-size-incr')[0].tolist())|set(target('breast/nipple-point-decr')[0].tolist());s={i for i in s if i<13380};nb={}
    for f,g in zip(base()[2],base()[4]):
        if g=='body':
            for a,b in zip(f,f[1:]+f[:1]):nb.setdefault(a,set()).add(b);nb.setdefault(b,set()).add(a)
    for _ in range(3):s|={b for a in s for b in nb.get(a,())}
    s=sorted(s);return np.array(s),[np.array(sorted(nb[i])) for i in s]
def plain(V):
    i,nb=soft_()
    for _ in range(40):V[i]=np.array([V[n].mean(0) for n in nb])
    return V
class Clo:
    def __init__(s,p):
        s.V,s.VT,s.F,s.FT,s.G=obj(p[:-6]+'.obj' if os.path.exists(p[:-6]+'.obj') else [os.path.join(os.path.dirname(p),f) for f in os.listdir(os.path.dirname(p)) if f.endswith('.obj')][0])
        s.sc=[None]*3;s.I=[];s.W=[];s.D=[];s.dele=set();st=0
        for l in open(p,errors='replace'):
            q=l.split()
            if not q or q[0][0]=='#': continue
            if q[0] in('x_scale','y_scale','z_scale'): s.sc['xyz'.index(q[0][0])]=(int(q[1]),int(q[2]),float(q[3]));continue
            if q[0]=='verts': st=1;continue
            if q[0]=='delete_verts': st=2;continue
            if st==1 and q[0].lstrip('-').isdigit():
                if len(q)==1: s.I.append([int(q[0])]*3);s.W.append([1,0,0]);s.D.append([0,0,0])
                else: s.I.append([int(x) for x in q[:3]]);s.W.append([float(x) for x in q[3:6]]);s.D.append([float(x) for x in q[6:9]])
            elif st==1 and s.I and q[0]!='material': st=st
        s.I=np.array(s.I);s.W=np.array(s.W);s.D=np.array(s.D)
    def fit(s,V):
        k=np.array([abs(V[a][i]-V[b][i])/c if (q:=s.sc[i]) and (a:=q[0],b:=q[1],c:=q[2]) else 1 for i in range(3)])
        return (V[s.I]*s.W[:,:,None]).sum(1)+s.D*k
