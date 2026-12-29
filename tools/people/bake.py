# Bakes the people: parts of bodies and clothes in one standing pose, their shapes, weights, levels of detail and maps, into one packed file. Format: src/bodies.h
import sys,os,pickle,glob,struct,zlib,ctypes;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import mh,rig,arms,numpy as np,clothes as c
from PIL import Image
from scipy.spatial import cKDTree
from scipy.fft import dctn
from scipy.ndimage import gaussian_filter
H=os.path.dirname(os.path.abspath(__file__));thinlib=ctypes.CDLL(H+'/thin.so');raylib=ctypes.CDLL(H+'/ray.so')
dp=lambda a:a.ctypes.data_as(ctypes.POINTER(ctypes.c_double));ip=lambda a:a.ctypes.data_as(ctypes.POINTER(ctypes.c_int))
C={'caucasian':1};BI=rig.BI;W=c.W
BV,BVT,BF,BFT,BG=mh.base();BODYF=[(f,t) for f,t,g in zip(BF,BFT,BG) if g=='body']
# ---- shapes: what a figure is mixed from. Every delta is a finished body less the plain one of its sex, both in the standing pose
DET={}  # name: (targets that go up, targets that go down)
def det(n,up,down=()):DET[n]=([u for u in up],[d for d in down])
two=lambda s:[s%'l',s%'r']
det('fat',['head/head-fat-incr'],['head/head-fat-decr']);det('oval',['head/head-oval']);det('round',['head/head-round']);det('square',['head/head-square']);det('triang',['head/head-invertedtriangular'])
det('wide',['head/head-scale-horiz-incr'],['head/head-scale-horiz-decr']);det('tall',['head/head-scale-vert-incr'],['head/head-scale-vert-decr'])
det('brow',['eyebrows/eyebrows-trans-forward'],['eyebrows/eyebrows-trans-backward']);det('temple',['forehead/forehead-temple-incr'],['forehead/forehead-temple-decr'])
det('browang',['eyebrows/eyebrows-angle-up'],['eyebrows/eyebrows-angle-down']);det('browup',['eyebrows/eyebrows-trans-up'],['eyebrows/eyebrows-trans-down'])
det('eyesize',two('eyes/%s-eye-scale-incr'),two('eyes/%s-eye-scale-decr'));det('eyegap',two('eyes/%s-eye-trans-out'),two('eyes/%s-eye-trans-in'));det('eyetilt',two('eyes/%s-eye-corner2-up'),two('eyes/%s-eye-corner2-down'))
det('eyefold',two('eyes/%s-eye-eyefold-down')+two('eyes/%s-eye-epicanthus-in'));det('eyebag',two('eyes/%s-eye-bag-incr'),two('eyes/%s-eye-bag-decr'));det('eyedeep',two('eyes/%s-eye-push1-in'),two('eyes/%s-eye-push1-out'))
det('nosewide',['nose/nose-scale-horiz-incr'],['nose/nose-scale-horiz-decr']);det('noselong',['nose/nose-scale-vert-incr'],['nose/nose-scale-vert-decr']);det('noseout',['nose/nose-scale-depth-incr'],['nose/nose-scale-depth-decr'])
det('nosehump',['nose/nose-hump-incr'],['nose/nose-curve-concave']);det('nosetip',['nose/nose-point-up'],['nose/nose-point-down']);det('nostril',['nose/nose-width3-incr'],['nose/nose-width3-decr'])
det('mouthwide',['mouth/mouth-scale-horiz-incr'],['mouth/mouth-scale-horiz-decr']);det('lipup',['mouth/mouth-upperlip-volume-incr','mouth/mouth-upperlip-height-incr'],['mouth/mouth-upperlip-volume-decr','mouth/mouth-upperlip-height-decr']);det('liplow',['mouth/mouth-lowerlip-volume-incr','mouth/mouth-lowerlip-height-incr'],['mouth/mouth-lowerlip-volume-decr','mouth/mouth-lowerlip-height-decr'])
det('mouthup',['mouth/mouth-trans-up'],['mouth/mouth-trans-down']);det('laugh',['mouth/mouth-laugh-lines-in'],['mouth/mouth-laugh-lines-out'])
det('cheekbone',two('cheek/%s-cheek-bones-incr'),two('cheek/%s-cheek-bones-decr'));det('cheek',two('cheek/%s-cheek-volume-incr'),two('cheek/%s-cheek-volume-decr'))
det('chinwide',['chin/chin-width-incr'],['chin/chin-width-decr']);det('chintall',['chin/chin-height-incr'],['chin/chin-height-decr']);det('chinout',['chin/chin-prominent-incr'],['chin/chin-prominent-decr']);det('jaw',['chin/chin-bones-incr'],['chin/chin-bones-decr'])
det('earsize',two('ears/%s-ear-scale-incr'),two('ears/%s-ear-scale-decr'));det('earout',two('ears/%s-ear-wing-incr'),two('ears/%s-ear-wing-decr'));det('dblchin',['neck/neck-double-incr'],['neck/neck-double-decr']);det('neckwide',['neck/neck-scale-horiz-incr'],['neck/neck-scale-horiz-decr'])
X_='expression/units/caucasian/'
det('mouthang',['mouth/mouth-angles-up'],['mouth/mouth-angles-down']);det('browsoft',[X_+'eyebrows-left-inner-up',X_+'eyebrows-right-inner-up'],[X_+'eyebrows-left-down',X_+'eyebrows-right-down']);det('smiles',[X_+'mouth-corner-puller'])
det('blink',[X_+'eye-left-closure',X_+'eye-right-closure']);det('open',[X_+'mouth-open']);det('smile',[X_+'mouth-corner-puller']);det('purse',[X_+'mouth-pursing']);det('browmove',[X_+'eyebrows-left-up',X_+'eyebrows-right-up'],[X_+'eyebrows-left-down',X_+'eyebrows-right-down'])
BODYS=['fem','heavy','thin','musc','old','asian','african']
# Order of HandPose in characters.h. Thumb opposition and the three bends of each finger.
POSES = {
    'grip':   (.76, [(27,29,26),(63,76,43),(66,76,46),(70,78,46),(74,78,46)]),
    'cup':    (.88, [(16,16,13),(29,34,25),(34,39,25),(37,42,27),(38,47,29)]),
    'point':  (.45, [(22,25,15),(-2,4,2),(52,73,40),(61,76,44),(68,77,40)]),
    'spread': (.13, [(-5,3,1),(-3,3,3),(-4,4,1),(-2,6,2),(1,8,4)]),
    'mobile': (.76, [(15,26,12),(-1,9,8),(-6,3,8),(-5,4,7),(3,18,16)]),
    'handle': (.61, [(17,27,20),(47,65,37),(52,69,33),(56,71,33),(63,69,37)]),
    'trigger':(.66, [(12,22,12),(2,31,17),(42,64,34),(44,67,35),(48,68,36)]),
    'tray':   (.92, [(14,13,4),(-1,1,2),(-3,1,1),(-3,1,1),(0,4,1)]),
    'shutter':(.19, [(3,8,6),(12,28,21),(34,46,21),(41,50,26),(48,58,27)]),
    'rail':   (.22, [(2,6,6),(47,69,44),(51,68,42),(51,68,41),(49,68,40)]),
    'wheel':  (.71, [(18,28,19),(39,61,34),(41,65,32),(43,68,32),(45,68,36)])
}
HANDS=list(POSES)
NAMES=BODYS+list(DET)+HANDS;NI={n:i for i,n in enumerate(NAMES)}
def posed(V0,s,fem):
    V=rig.G(V0*.1);V[:,1]-=V[:13380,1].min();js=rig.mhskel(V);return V,rig.mats(js,rig.stand(fem),s)
MAC={'heavy':dict(wei=1.),'thin':dict(wei=0.),'musc':dict(mus=1.),'old':dict(old=1.),'asian':dict(race={'asian':1}),'african':dict(race={'african':1})}
def mac(fem,**k):
    d=dict(old=.2,mus=.5,wei=.5,race=C);d.update(k);return mh.shape(mh.macro(fem,d['old'],d['mus'],d['wei'],d['race']))
EXT=slice(0,19158)
WX=None
def allweights():  # helpers too: eyes, teeth, lashes go with the head
    w=np.zeros((19158,len(rig.B)));w[:13380]=W;w[13380:,BI['head']]=1;return w
WX=allweights()
Z={}
def zero(fem):
    if fem not in Z:
        V0=mac(fem);V,M=posed(V0,rig.SEXS[fem],fem);Z[fem]=V0,V,M,rig.skin(V,WX,M)
    return Z[fem]
print('shapes');D={}  # name -> {sex: delta of all corners}
P0={f:zero(f)[3] for f in(0,1)}
D['fem']={0:P0[1]-P0[0],1:P0[1]-P0[0]}
for n,k in MAC.items():
    D[n]={}
    for f in(0,1):
        V,M=posed(mac(f,**k),rig.SEXS[f],f);D[n][f]=rig.skin(V,WX,M)-P0[f]
def step(up,f):  # a change of the face alone, without the pose being worked out again
    V0,_,M,_=zero(f);d=np.zeros((19158,3))
    for t in up:
        i,x=mh.target(t);q=i<19158;np.add.at(d,i[q],x[q])
    R=np.einsum('vb,bij->vij',WX,M[:,:3,:3]);return np.einsum('vij,vj->vi',R,rig.G(d*.1))
for n,(u,d) in DET.items():
    D[n]={}
    for f in(0,1):D[n][f]=(step(u,f)-step(d,f))/2 if d else step(u,f)
# ---- hands: fingers curled about their own joints
import json
FW=json.load(open(mh.R+'/data/rigs/default_weights.mhw'))['weights']
def curl(P,V0,M,deg,thumb):
    P=P.copy();V=rig.G(V0*.1);V[:,1]-=V[:13380,1].min()
    for q,s in((0,'.L'),(1,'.R')):
        R=M[BI['hand'+'LR'[q]]];jt=lambda b,e='head':(R@np.r_[rig.J(V,b+s,e),1])[:3]
        js=rig.stand(False);pm=rig.n_(jt('finger3-1')-jt('wrist'));side=rig.n_(jt('finger2-1')-jt('finger5-1'));palm=rig.n_(np.cross(side,pm))*(1 if q else -1)
        inn=np.array([0,0,-1.]) if q else np.array([0,0,1.])
        if np.dot(palm,inn)<0:palm=-palm
        for f in range(1,6):
            T=np.eye(4)
            for k in range(1,4):
                b=f'finger{f}-{k}';h=jt(b);t=jt(b,'tail');d=rig.n_(t-h);a=deg[f-1][k-1]*np.pi/180
                ax=rig.n_(np.cross(d,palm)) if f>1 else rig.n_(np.cross(d,rig.n_(palm*thumb+(jt('finger3-1')-h)*8)))
                K=np.array([[0,-ax[2],ax[1]],[ax[2],0,-ax[0]],[-ax[1],ax[0],0]]);r=np.eye(3)+np.sin(a)*K+(1-np.cos(a))*K@K;A=np.eye(4);A[:3,:3]=r;A[:3,3]=h-r@h;T=T@A
                l=[(i,w) for i,w in FW[b+s] if i<13380];i=np.array([x[0] for x in l]);w=np.array([x[1] for x in l])[:,None]
                src=ORIG[i];P[i]+=w*((np.c_[src,np.ones(len(i))]@T.T)[:,:3]-src)
    return P
ORIG=P0[0].copy()
RELAX=[(8,10,8),(12,16,9),(15,21,13),(18,25,14),(22,28,16)]
V0m=zero(0)[0]
base_=curl(ORIG,V0m,zero(0)[2],RELAX,.35)
for n,(th,dg) in POSES.items():
    d=curl(ORIG,V0m,zero(0)[2],dg,th)-base_
    if n=='mobile': arms.cradle(base_,d,FW)
    if n=='tray': arms.rim(base_,d,FW)
    if n in ('rail','trigger','wheel'): arms.contact(base_,d,FW,n)
    if n in ('cup','handle'): arms.around(base_,d,FW,n=='cup')
    D[n]={0:d,1:d}
hd=base_-P0[0];P0={f:P0[f]+hd for f in(0,1)}
# ---- parts
PARTS=[];TEX=[]
def weld(F,T):  # quads with corners and uv into triangles
    a=[];b=[]
    for f,t in zip(F,T):
        for k in range(1,len(f)-1):a.append((f[0],f[k],f[k+1]));b.append((t[0],t[k],t[k+1]))
    return np.array(a,np.int32),np.array(b,np.int32)
def nor(P,F):
    N=np.zeros_like(P);n=np.cross(P[F[:,1]]-P[F[:,0]],P[F[:,2]]-P[F[:,0]])
    for k in range(3):np.add.at(N,F[:,k],n)
    return N/(np.linalg.norm(N,axis=1,keepdims=True)+1e-12)
def opened(P,N,occ,rays=96,reach=.12):
    o=np.zeros(len(P));occ=np.ascontiguousarray(occ,float);P=np.ascontiguousarray(P,float);N=np.ascontiguousarray(N,float);raylib.open_(len(P),dp(P),dp(N),len(occ),dp(occ),rays,ctypes.c_double(reach),dp(o));return o
def part(name,P,Fq,Tq,UV,w,deltas,want,imp=None,ao=None,zone=None,tex=255,kind=0,two=0):
    F,T=weld(Fq,Tq);F=np.ascontiguousarray(F);T=np.ascontiguousarray(T);n=len(P);imp=np.ones(n) if imp is None else np.ascontiguousarray(imp,float);P=np.ascontiguousarray(P,float)
    # A seam or folded lock may keep thin from reaching the requested count.
    want=[min(want[0],len(F)),*want[1:]];wa=np.array(want,np.int32);cnt=np.zeros(4,np.int32);tot=len(F)*4;oP=np.zeros((tot,3),np.int32);oT=np.zeros((tot,3),np.int32)
    k=thinlib.thin(n,dp(P),dp(imp),len(F),ip(F.copy()),ip(T.copy()),4,ip(wa),ip(cnt),ip(oP),ip(oT));L=[];at=0
    for q in cnt:L.append((oP[at:at+q].copy(),oT[at:at+q].copy()));at+=q
    # corners in the order the coarse levels want them
    order={};nv=[0]*4
    for l in(3,2,1,0):
        for a,b in zip(L[l][0].ravel().tolist(),L[l][1].ravel().tolist()):order.setdefault((a,b),len(order))
        nv[l]=len(order)
    pos={};pi=[];uv=[]
    for a,b in order:pi.append(pos.setdefault(a,len(pos)));uv.append(UV[b])
    keep=np.array(list(pos));idx=[np.array([order[(a,b)] for a,b in zip(p.ravel().tolist(),t.ravel().tolist())],np.uint16) for p,t in L]
    npo=[int(np.max(np.array(pi)[:nv[l]]))+1 for l in range(4)]
    PARTS.append(dict(name=name,kind=kind,two=two,tex=tex,P=P[keep],pi=np.array(pi),uv=np.array(uv),w=w[keep],ao=(np.ones(n) if ao is None else ao)[keep],zone=(np.zeros(n) if zone is None else zone)[keep],D={k:v[keep] for k,v in deltas.items()},idx=idx,nv=nv,np=npo))
    print('%-10s corners %5d triangles %s'%(name,len(order),[len(i)//3 for i in idx]),flush=True);return PARTS[-1]
def cut(mask):  # the faces of the body whose corners are all in the mask, numbered anew
    fs=[(f,t) for f,t in BODYF if mask[f].all()];ix=sorted({v for f,_ in fs for v in f});m={v:i for i,v in enumerate(ix)};return np.array(ix),[[m[v] for v in f] for f,_ in fs],[t for _,t in fs]
both=lambda n,ix:(D[n][0][ix]+D[n][1][ix])/2
Pm=P0[0];occ_all=lambda f:P0[f][np.array(weld([a for a,_ in BODYF],[b for _,b in BODYF])[0])].reshape(-1,3,3)
OCC=occ_all(0);HEADW=W[:,BI['head']]+W[:,BI['neck']];ARM=W[:,BI['uarmL']]+W[:,BI['uarmR']]
# head, neck and what a collar leaves open. zone 1: only seen in an open collar
m=np.zeros(19158,bool);b13=np.arange(13380);y=Pm[:,1];z=np.abs(Pm[:,2]);m[:13380]=(HEADW>.5)|((y[:13380]>1.29)&(z[:13380]<.115)&(ARM<.25)&(Pm[:13380,0]>.035))|((y[:13380]>1.405)&(z[:13380]<.12)&(ARM<.4))
tong=np.zeros(19158,bool)
ix,Fh,skinUV=cut(m);HIX=ix
j=rig.stand(False)
def huv(P):  # round the head, more room for the face
    a=np.arctan2(P[:,2],P[:,0]-.028);t=np.abs(a)/np.pi;u=.5+.5*np.sign(a)*(1-(1-np.clip(t,0,1))**1.7);y=P[:,1]
    return np.stack([u,np.interp(y,[1.26,1.43,1.665,1.73],[.0,.17,.93,1.])],1)
HUV=huv(Pm[ix]);UVh=[*HUV.tolist()];Th=[]
for f in Fh:
    q=[*f]
    if np.ptp(HUV[f,0])>.5:  # over the seam at the back
        q=[]
        for v in f:
            if HUV[v,0]<.5:UVh.append([HUV[v,0]+1,HUV[v,1]]);q.append(len(UVh)-1)
            else:q.append(v)
    Th.append(q)
# one uv corner a position over the seam
sm={};
for t in Th:
    for i,v in enumerate(t):
        if v>=len(ix):
            k=tuple(np.round(UVh[v],6));t[i]=sm.setdefault(k,v)
UVh=np.array(UVh)
Nh=nor(P0[0],weld([a for a,_ in BODYF],[b for _,b in BODYF])[0])
print('light');aoh=opened(Pm[ix],Nh[ix],OCC,160,.10)
def mag(ns):
    m=np.zeros(19158)
    for n in ns:
        i,d=mh.target(n);q=i<19158;m[i[q]]=np.maximum(m[i[q]],np.linalg.norm(d[q],axis=1)/np.linalg.norm(d[q],axis=1).max())
    return m
imp=1+30*np.clip(mag(two('eyes/%s-eye-scale-incr'))*1.5,0,1)[ix]+14*mag(['mouth/mouth-scale-horiz-incr'])[ix]+10*mag(['nose/nose-scale-horiz-incr'])[ix]
imp*=np.where(y[ix]<1.45,.6,1)*np.where((Pm[ix,0]-j[rig.HEAD][0])<-.02,.35,1)
# Preserve the rim of the ear in profile.
imp+=9*mag(two('ears/%s-ear-scale-incr'))[ix]
zone=((y[ix]<1.395)|(z[ix]>.075)&(y[ix]<1.43)).astype(float)
face=[n for n in NAMES if n not in HANDS]
part('head',Pm[ix],Fh,Th,UVh,W[ix],{n:both(n,ix) for n in face},[7950,2460,620,170],imp,aoh,zone,tex=0,kind=1)
# eyes, lashes, teeth
def helper(g):
    fs=[(f,t) for f,t,q in zip(BF,BFT,BG) if q in g];ix=sorted({v for f,_ in fs for v in f});m={v:i for i,v in enumerate(ix)};return np.array(ix),[[m[v] for v in f] for f,_ in fs],[t for _,t in fs]
ix,F,_=helper(('helper-l-eye','helper-r-eye'));Pe=Pm[ix];uv=np.zeros((len(ix),2))
for s in(-1,1):
    q=Pe[:,2]*s>0;cc=(Pe[q].min(0)+Pe[q].max(0))/2;r=(Pe[q,1].max()-Pe[q,1].min())/2;d=(Pe[q]-cc)/r;uv[q]=np.stack([.5+.5*np.where(d[:,0]>-.1,d[:,2],np.sign(d[:,2]+1e-9)),.5+.5*d[:,1]],1);print('eye',cc.round(4),round(r,4))
    # The eyeball centres are slightly nasal of the sight lines.
    uv[q,0]=np.clip(uv[q,0]-.047*s,0,1)
part('eyes',Pe,F,[list(f) for f in F],uv,WX[ix],{n:both(n,ix) for n in face if n not in('blink','open','smile','purse','browmove','smiles','browsoft','mouthang')},[280,140,48,16],tex=255,kind=2)
ix,F,_=helper(('helper-upper-teeth','helper-lower-teeth'));part('teeth',Pm[ix]-[.012,0,0],F,[list(f) for f in F],Pm[ix][:,1:],WX[ix],{n:both(n,ix) for n in face},[200,60,8,2],tex=255,kind=3)
# arms with hands. zone: 0 the hand and wrist, 1 the lower arm, 2 up into the sleeve
A=sum(W[:,BI[a+q]] for a in('uarm','uarm2','farm','farm2','hand') for q in 'LR');m=np.zeros(19158,bool);m[:13380]=(A>.72)
hx=lambda q:j[rig.HAR if q else rig.HAL];el=j[rig.ELR]
ix,F,T=cut(m)
# Give the elbow enough rings to roll, keeping the distant budgets.
Sarm,Farm=c.catmull(len(ix),F)
Uarm,Tarm=c.catmull(len(BVT),T,False)
Pa=Sarm@Pm[ix];Wa=Sarm@W[ix]
up_=np.linalg.norm(Pa*[1,1,0]+np.abs(Pa)*[0,0,1]-j[rig.HAR],axis=1)
ha=np.maximum(Wa[:,BI['handL']],Wa[:,BI['handR']])
zn=np.where((ha>.02)&(up_<.24)|(up_<.050),0,np.where(up_<.262,1,2)).astype(float)
Da={n:Sarm@both(n,ix) for n in ('fem','heavy','thin','musc','old')}
Da.update({n:Sarm@D[n][0][ix] for n in HANDS})
Pa_ao=Sarm@opened(Pm[ix],Nh[ix],OCC,64,.04)
arm = part('arms',Pa,Farm,Tarm,Uarm@BVT,Wa,Da,[6800,1400,300,96],1+5*ha+6*np.exp(-((up_-.256)/.055)**2),Pa_ao,zn,tex=255,kind=1)
arms.under(arm['P'],arm['D'],arm['ao'])
# Extend the leg under the cloth so a deep bend cannot pull it out of the hem.
m=np.zeros(19158,bool);m[:13380]=(y[:13380]<.804)&(y[:13380]>.045)&(ARM<.1)&(A<.1)
ix,F,T=cut(m)
Sl,Fl=c.catmull(len(ix),F)
Ul,Tl=c.catmull(len(BVT),T,False)
Pl=Sl@Pm[ix]
knee_=np.exp(-((Pl[:,1]-.50)/.070)**2)
# Keep enough corners to shape the shin inside the top of the sock.
rib_=np.exp(-((Pl[:,1]-.181)/.027)**2)
part('legs',Pl,Fl,Tl,Ul@BVT,Sl@W[ix],{n:Sl@both(n,ix) for n in('fem','heavy','thin','musc','old')},
     [2100,710,160,60],1+6*knee_+8*rib_,np.ones(len(Pl)),(Pl[:,1]>.53).astype(float),tex=255,kind=1)
# ---- things bound to a body: they follow its shapes
def follow(X,fem,names,k=10,soft=.012,only=None):
    src=P0[fem];ids=np.arange(13380) if only is None else np.flatnonzero(only[:13380]);d,i=cKDTree(src[ids]).query(X,k);w=1/(d+soft)**2;w/=w.sum(1,keepdims=True);i=ids[i];return {n:(D[n][fem][i]*w[:,:,None]).sum(1) for n in names},i,w
# ---- maps
def raster(S,UV,T,vals,far=None):  # draws corner values into a square map
    out=np.zeros((S,S,vals.shape[-1]));hit=np.zeros((S,S),bool);dep=np.full((S,S),-1e9)
    for t in range(len(T)):
        a,b,c_=UV[T[t]]*S;x0,x1=int(max(0,np.floor(min(a[0],b[0],c_[0])-.5))),int(min(S-1,np.ceil(max(a[0],b[0],c_[0])+.5)));y0,y1=int(max(0,np.floor(min(a[1],b[1],c_[1])-.5))),int(min(S-1,np.ceil(max(a[1],b[1],c_[1])+.5)))
        if x1<x0 or y1<y0:continue
        X,Y=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5);de=(b[1]-c_[1])*(a[0]-c_[0])+(c_[0]-b[0])*(a[1]-c_[1])
        if abs(de)<1e-12:continue
        u=((b[1]-c_[1])*(X-c_[0])+(c_[0]-b[0])*(Y-c_[1]))/de;v=((c_[1]-a[1])*(X-c_[0])+(a[0]-c_[0])*(Y-c_[1]))/de;w=1-u-v;e=-.04;q=(u>=e)&(v>=e)&(w>=e)
        if not q.any():continue
        if far is not None:
            dd=u*far[t][0]+v*far[t][1]+w*far[t][2];ds=dep[y0:y1+1,x0:x1+1];q=q&(dd>ds);ds[q]=dd[q]
        val=vals[t];o=u[...,None]*val[0]+v[...,None]*val[1]+w[...,None]*val[2];sub=out[y0:y1+1,x0:x1+1];sub[q]=o[q];hit[y0:y1+1,x0:x1+1]|=q
    return out,hit
def fill(im,hit,n=24):  # colours run over the edge of every patch
    im=im.copy();hit=hit.copy()
    for _ in range(n):
        s=np.zeros_like(im);k=np.zeros(hit.shape)
        for dy,dx in((0,1),(1,0),(0,-1),(-1,0)):h=np.roll(hit,(dy,dx),(0,1));s+=np.roll(im,(dy,dx),(0,1))*h[...,None];k+=h
        q=(~hit)&(k>0);im[q]=s[q]/k[q][:,None];hit|=q
    return im,hit
def tex(name,im,q):TEX.append((name,np.clip(im,0,1),q));return len(TEX)-1
exec(open(H+'/faces.py').read())
exec(open(H+'/dress.py').read())
exec(open(H+'/hats.py').read())
exec(open(H+'/shoes.py').read())
exec(open(H+'/gear.py').read())
exec(open(H+'/ink.py').read())
TEX.extend(skinMaps)  # extra 1024 layers follow the numbered clothes
exec(open(H+'/pack.py').read())
