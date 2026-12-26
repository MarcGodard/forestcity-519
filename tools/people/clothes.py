# Garments: which piece, on which sex, how loose. Makes the input of the drape (drape.py runs in Blender) and reads its output.
import sys,os,pickle,glob;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import mh,rig,numpy as np
from comp import comps
from scipy.spatial import cKDTree
import scipy.sparse as sp
C={'caucasian':1}
def catmull(n,F,smooth=True):  # one step: matrix from old corners to new ones, new quads; the first n corners are the old ones
    E={};fe=[]
    for q in F:
        fe.append([E.setdefault((min(a,b),max(a,b)),len(E)) for a,b in zip(q,q[1:]+q[:1])])
    ne=len(E);nf=len(F);ev=np.array(list(E));ef=[[] for _ in range(ne)];vf=[[] for _ in range(n)];ve=[[] for _ in range(n)]
    for i,(q,e) in enumerate(zip(F,fe)):
        for v in q:vf[v].append(i)
        for k in e:ef[k].append(i)
    for k,(a,b) in enumerate(ev):ve[a].append(k);ve[b].append(k)
    R=[];
    def add(r,d):
        for c,w in d.items():R.append((r,c,w))
    def acc(d,c,w):d[c]=d.get(c,0)+w
    fd=[{} for _ in F]
    for i,q in enumerate(F):
        for v in q:acc(fd[i],v,1/len(q))
    for v in range(n):
        d={};b=[k for k in ve[v] if len(ef[k])==1]
        if not smooth or not ve[v] or len(b)>2:d={v:1.}
        elif b:
            if len(b)==2:
                acc(d,v,.75)
                for k in b:acc(d,ev[k][0]+ev[k][1]-v,.125)
        else:
            m=len(ve[v]);nf_=len(vf[v]);acc(d,v,(m-3)/m)
            for k in ve[v]:acc(d,v,1/m/m);acc(d,ev[k][0]+ev[k][1]-v,1/m/m)
            for f in vf[v]:
                for c,w in fd[f].items():acc(d,c,w/m/nf_)
        add(v,d or {v:1.})
    for k in range(ne):
        a,b=ev[k];d={}
        if smooth and len(ef[k])==2:
            acc(d,a,.25);acc(d,b,.25)
            for f in ef[k]:
                for c,w in fd[f].items():acc(d,c,w*.25)
        else:acc(d,a,.5);acc(d,b,.5)
        add(n+k,d)
    G=[]
    for i,(q,e) in enumerate(zip(F,fe)):
        add(n+ne+i,fd[i])
        for j in range(len(q)):G.append([q[j],n+e[j],n+ne+i,n+e[j-1]])
    r,c,w=zip(*R);return sp.csr_matrix((w,(r,c)),shape=(n+ne+nf,n)),G
def piece(name,root):  # corners, quads, uv corners of one piece
    q=mh.Clo(glob.glob(mh.R+f'/pack/clothes/{name}/*.mhclo')[0]);c=comps(len(q.V),q.F);roots=root if isinstance(root,(list,tuple)) else [root]
    keep=np.isin(c,roots);ix=np.flatnonzero(keep);m=-np.ones(len(q.V),int);m[ix]=range(len(ix))
    F=[[int(m[v]) for v in f] for f in q.F if keep[f[0]]];T=[t for f,t in zip(q.F,q.FT) if keep[f[0]]]
    return q,ix,F,T
BODY={}
def body(fem,old=.2,mus=.5,wei=.5,race=C):
    k=(fem,old,mus,wei,tuple(race.items()))
    if k not in BODY:
        V0=mh.shape(mh.macro(fem,old,mus,wei,race));V=rig.G(V0*.1);o=V[:13380,1].min();V[:,1]-=o;js=rig.mhskel(V);M=rig.mats(js,rig.stand(fem>.5),rig.SEXS[int(fem>.5)]);BODY[k]=V0,V,o,M,rig.skin(V[:13380],W,M)
    return BODY[k]
W=rig.weights()
def bind(X,V):
    d,i=cKDTree(V[:13380]).query(X,8);w=1/(d+.006)**2;w/=w.sum(1,keepdims=True);return (W[i]*w[:,:,None]).sum(1)
def loops(F):
    c={}
    for q in F:
        for a,b in zip(q,q[1:]+q[:1]):c[(a,b)]=1
    nx={b:a for a,b in c if (b,a) not in c};L=[]   # border, against the quads' own way
    while nx:
        a=next(iter(nx));l=[a]
        while (b:=nx.pop(l[-1],None)) is not None and b!=a:l.append(b)
        L.append(l)
    return L
# name: sex, source, piece, out along the normal, wider, longer, hem longer by metres, options (st: stiffness)
P={
 'm_tee':(0,'male_casualsuit04',442,.004,1.07,1.03,0,{}),
 'm_shirt':(0,'male_casualsuit03',385,.005,1.06,1.04,0,{'st':1.6}),
 'm_open':(0,'male_casualsuit03',385,.005,1.06,1.04,0,{'st':1.6}),
 'm_sweater':(0,'male_casualsuit02',1583,.010,1.07,1.05,0,{'st':2.5}),
 'm_jeans':(0,'male_casualsuit04',1456,.004,1.05,1.05,0,{'st':2.0}),
 'm_trousers':(0,'male_elegantsuit01',309,.004,1.03,1.03,0,{'st':1.4}),
 'm_coat':(0,'male_casualsuit02',1583,.026,1.05,1.03,.26,{'st':6}),
 'm_parka':(0,'male_casualsuit02',1583,.034,1.05,1.04,.09,{'st':5}),
 'f_tee':(1,'female_casualsuit01',1092,.006,1.09,1.03,0,{}),
 'f_shirt':(1,'female_elegantsuit01',430,.006,1.08,1.03,0,{'st':1.6}),
 'f_sweater':(1,'male_casualsuit02',1583,.006,1.05,1.03,0,{'st':2.5}),
 'f_jeans':(1,'female_casualsuit01',1957,.006,1.07,1.03,0,{'st':2.0}),
 'f_skirt':(1,'female_elegantsuit01',240,.007,1.07,1.0,.16,{}),
 'f_coat':(1,'male_casualsuit02',1583,.020,1.04,1.03,.30,{'st':6}),
 'f_parka':(1,'male_casualsuit02',1583,.028,1.05,1.04,.10,{'st':5}),
}
def normals(X,F):
    N=np.zeros_like(X);f=np.array(F);n=np.cross(X[f[:,2]]-X[f[:,0]],X[f[:,3]]-X[f[:,1]])
    for k in range(4):np.add.at(N,f[:,k],n)
    return N/(np.linalg.norm(N,axis=1,keepdims=True)+1e-12)
def make(name):
    fem,src,root,out,wide,long_,hem,o=P[name];V0,V,off,M,B=body(fem);q,ix,F,T=piece(src,root)
    X=rig.G(q.fit(V0)*.1)[ix];X[:,1]-=off;w=bind(X,V);UV=[list(u) for u in q.VT]
    F=[list(map(int,f)) if len(f)==4 else list(map(int,[*f,f[-1]])) for f in F];T=[list(t) if len(t)==4 else [*t,t[-1]] for t in T]
    X=X+normals(X,F)*out;Y=rig.skin(X,w,M)
    if hem:  # more cloth below the hem, ring by ring
        l=min([l for l in loops(F) if abs(Y[l,2].mean())<.05 and len(l)>30],key=lambda l:Y[l,1].mean());k=max(2,int(round(hem/.035)));Y=list(Y);w=list(w);c=np.mean([Y[i] for i in l],0);was=l;d=hem/k;n=len(l)
        at=np.r_[0,np.cumsum([np.linalg.norm(Y[l[(i+1)%n]]-Y[l[i]]) for i in range(n)])];Lg=at[-1]
        def uvrow(r):
            b=len(UV)
            for i in range(n+1):UV.append([.02+.9*at[i]/1.4,-.02-r*d*.9/1.4])
            return b
        ur=uvrow(0);lw=np.array([w[i] for i in l]);tl=rig.BI['thighL'];tr=rig.BI['thighR']
        for r in range(1,k+1):
            now=[]
            for m_,i in enumerate(l):
                p=np.array(Y[i])+[0,-d*r,0];p=p+rig.n_((p-c)*[1,0,1])*(.004*r);now.append(len(Y));Y.append(p)
                z=np.clip(.5+p[2]/.18,0,1);z=z*z*(3-2*z);v=np.zeros(len(rig.B));g=min(1,r*d/.16);v[tl],v[tr]=1-z,z;w.append(lw[m_]*(1-g)+v*g)
            un=uvrow(r)
            for i in range(n):
                j=(i+1)%n;F.append([was[i],was[j],now[j],now[i]]);T.append([ur+i,ur+i+1,un+i+1,un+i])
            was=now;ur=un
        Y=np.array(Y);w=np.array(w)
    UV=np.array(UV)
    S1,F1=catmull(len(Y),F);S2,F2=catmull(S1.shape[0],F1);U1,T1=catmull(len(UV),T,False);U2,T2=catmull(U1.shape[0],T1,False)
    return dict(name=name,fem=fem,F0=F,F1=F1,F2=F2,T1=T1,T2=T2,UV1=U1@UV,UV2=U2@(U1@UV),Y0=Y,Y1=S1@Y,Y2=S2@(S1@Y),w1=S1@w,settled=True,wide=wide,long=long_,o=o)
def clear(Y,F,fem,gap=.0065,rounds=6):  # cloth that starts inside the body, or on it, throws the solver
    B=body(fem)[4];BFq=[[*f,f[-1]] if len(f)==3 else list(f) for f,g in zip(mh.base()[2],mh.base()[4]) if g=='body'];N=normals(B,BFq);t=cKDTree(B);f=np.array(F);e=np.concatenate([f[:,[0,1]],f[:,[1,2]],f[:,[2,3]],f[:,[3,0]]]);e=np.concatenate([e,e[:,::-1]]);n=np.maximum(1,np.bincount(e[:,0],minlength=len(Y)))[:,None]
    for k in range(rounds):
        d,i=t.query(Y,4);p=(B[i]).mean(1);m=N[i].mean(1);m/=np.linalg.norm(m,axis=1,keepdims=True)+1e-9;h=((Y-p)*m).sum(1);mv=np.clip(gap-h,0,.02)*(d[:,0]<.09)
        M_=m*mv[:,None];A=np.zeros_like(M_);np.add.at(A,e[:,0],M_[e[:,1]]);Y=Y+np.where(mv[:,None]>0,M_,A/n*.5)
    return Y
SHOES={0:'shoes04',1:'shoes01'}
def shoes(fem,n=None):
    V0,V,off,M,B=body(fem);n=n or SHOES[fem];q=mh.Clo(glob.glob(mh.R+f'/pack/clothes/{n}/*.mhclo')[0]);X=rig.G(q.fit(V0)*.1);X[:,1]-=off;w=bind(X,V);return rig.skin(X,w,M),q.F,q,w
if __name__=='__main__':
    F=[f for f,g in zip(mh.base()[2],mh.base()[4]) if g=='body']
    for n in sys.argv[1:] or list(P):
        g=make(n);g['Y2']=clear(g['Y2'],g['F2'],g['fem']);B=body(g['fem'])[4];S=shoes(g['fem'])
        pickle.dump(g,open(mh.R+f'/sim/{n}.g','wb'));pickle.dump(dict(Y=g['Y2'],F=g['F2'],wide=g['wide'],long=g['long'],st=g['o'].get('st',1),B=B,BF=F,SV=S[0],SF=S[1],legs='jean' in n or 'trous' in n,skirt='skirt' in n,under=None if 'jean' in n or 'trous' in n or 'skirt' in n else mh.R+'/sim/'+n[0]+'_jeans'),open(mh.R+f'/sim/{n}.in','wb'));print(n,len(g['Y0']),len(g['Y1']),len(g['Y2']))
