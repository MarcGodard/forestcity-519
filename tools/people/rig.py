# The game's 23 joints, bone frames from them (the same rule as boneFrames() in src/bodies.h), and MakeHuman shapes put into the game's standing pose.
import sys,os,json;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import mh,numpy as np
from jt import J
PELVIS,CHEST,NECK,HEAD,LOOK,SHL,ELL,HAL,SHR,ELR,HAR,HIPL,KNL,ANL,HIPR,KNR,ANR,TOEL,TOER,SOL,SOR,PML,PMR=range(23)
THIGH,SHIN,UARM,FARM,ANKLE=.43,.42,.268,.256,.082
B=['pelvis','spine','chest','neck','head']+[a+q for q in 'LR' for a in('clav','uarm','uarm2','farm','farm2','hand')]+[a+q for q in 'LR' for a in('thigh','thigh2','shin','foot')]+['jaw']
BI={n:i for i,n in enumerate(B)}
n_=lambda v:v/max(1e-9,np.linalg.norm(v))
cr=np.cross
def proj(v,n):return v-n*np.dot(v,n)
def sm(a,b,x):
    t=min(1,max(0,(x-a)/(b-a)));return t*t*(3-2*t)
def fr(x,y,z,p):
    M=np.eye(4);M[:3,0]=x;M[:3,1]=y;M[:3,2]=z;M[:3,3]=p;return M
def yz(y,z,p):  # y kept, z as near as may be
    y=n_(y);z=n_(proj(z,y));return fr(cr(y,z),y,z,p)
def frames(j):
    F=[None]*len(B)
    hr=n_(j[HIPR]-j[HIPL]);sr=n_(j[SHR]-j[SHL]);up=n_(j[CHEST]-j[PELVIS]);nu=n_(j[NECK]-j[CHEST]);fw=n_(j[LOOK]-j[HEAD]);hu=n_(j[HEAD]-j[NECK]);hz=n_(cr(fw,hu))
    F[0]=yz(up,hr,j[PELVIS]);F[1]=yz(up+nu*.25,hr+sr,(j[PELVIS]+j[CHEST])*.5);F[2]=yz(nu+up*.5,sr,j[CHEST]);F[3]=yz(hu,sr+hz,j[NECK])
    y=n_(proj(hu,fw));F[4]=fr(fw,y,cr(fw,y),j[HEAD])
    F[BI['jaw']]=F[4]
    chest=F[2]
    for q in(0,1):
        o=1 if q else -1;S,E,H=(j[SHR],j[ELR],j[HAR]) if q else (j[SHL],j[ELL],j[HAL]);b=BI['clav'+'LR'[q]]
        c0=chest[:3,3]+chest[:3,1]*.07+chest[:3,2]*o*.02+chest[:3,0]*.02
        out=n_(S-c0);F[b]=fr(n_(cr(chest[:3,1],out*o)),n_(cr(out*o,n_(cr(chest[:3,1],out*o)))),out*o,S)
        u=n_(E-S);f=n_(H-E);h=cr(u,f);s=np.linalg.norm(h)     # hinge: points to his right for an elbow that folds forward
        k=sm(.04,.22,s)
        # the way the arm hangs, turned to where it points without a twist
        d0=n_(-chest[:3,1]+chest[:3,2]*o*.2);z=chest[:3,2]
        ax=cr(d0,u);c=np.dot(d0,u);zt=z+cr(ax,z)+cr(ax,cr(ax,z))/max(.15,1+c)
        zt=n_(proj(zt,u));hn=n_(proj(h/max(s,1e-6),u))
        z1=n_(zt*(1-k)+hn*k) if np.dot(zt,hn)>-.9 else hn
        F[b+1]=yz(-u,zt*.5+z1*.5,S);F[b+2]=yz(-u,z1,(S+E)*.5)
        zf=n_(proj(z1-u*0,f)+cr(cr(u,f),z1)*.0)
        pm=j[PMR if q else PML]-H;hz_=n_(proj(pm,f))*(o)*-1  # out of the back of the hand, to his right
        F[b+3]=yz(-f,zf,E);a=n_(proj(zf,f));w=hz_ if np.dot(a,hz_)>-.95 else a+f*.01
        F[b+4]=yz(-f,n_(a+w),(E+H)*.5);F[b+5]=yz(-f,hz_,H)
        P,K,A,T,SO=(j[HIPR],j[KNR],j[ANR],j[TOER],j[SOR]) if q else (j[HIPL],j[KNL],j[ANL],j[TOEL],j[SOL]);b=BI['thigh'+'LR'[q]]
        u=n_(K-P);f=n_(A-K);h=cr(f,u)*1.;s=np.linalg.norm(h);k=sm(.06,.3,s);tf=n_(T-A);ft=n_(cr(tf,n_(A-SO)))
        zt=n_(proj(hr,u));hn=n_(proj(h/max(s,1e-6),u)) if s>1e-6 else zt
        if np.dot(hn,zt)<0:hn=zt
        z1=n_(zt*(1-k)+hn*k)
        F[b]=yz(-u,zt*.6+z1*.4,P);F[b+1]=yz(-u,z1,(P+K)*.5);z2=n_(proj(z1,f));F[b+2]=yz(-f,z2*.7+n_(proj(ft,f))*.3,K);F[b+3]=fr(tf,n_(cr(ft,tf)),n_(cr(tf,n_(cr(ft,tf)))),A)
    return np.array(F)
def stand(fem):  # as solveBody() makes it for somebody who stands, arms a little off the body
    j=np.zeros((23,3));shw=.156 if fem else .177;U=np.array([0,1.,0]);X=np.array([1.,0,0]);Z=np.array([0,0,1.])
    j[PELVIS]=[0,.958,0];sp=n_(U+X*.045);j[CHEST]=j[PELVIS]+sp*.36;nk=n_(sp+U*.5);j[NECK]=j[CHEST]+nk*.138+X*.010;hd=n_(nk+U*.8+X*.25+X*.16);j[HEAD]=j[NECK]+hd*.131;j[LOOK]=j[HEAD]+X*.2
    for q in(0,1):
        o=1 if q else -1;S=j[CHEST]+nk*.047+Z*o*shw;d=n_(-U+Z*o*.20);f=n_(-U+Z*o*.13+X*.22);E=S+d*UARM;H=E+f*FARM
        a=(SHR,ELR,HAR,PMR) if q else (SHL,ELL,HAL,PML);j[a[0]]=S;j[a[1]]=E;j[a[2]]=H;j[a[3]]=H-n_(Z*o+X*-.35)*.07
        P=j[PELVIS]+Z*o*.095-U*.03;A=np.array([-.005,ANKLE,o*.102]);dd=A-P;L=np.linalg.norm(dd);u=dd/L;x=(THIGH**2-SHIN**2+L*L)/(2*L);h=max(0,THIGH**2-x*x)**.5;K=P+u*x+n_(proj(X+Z*o*.1,u))*h
        tf=n_(X+Z*o*.12);b=(HIPR,KNR,ANR,TOER,SOR) if q else(HIPL,KNL,ANL,TOEL,SOL);j[b[0]]=P;j[b[1]]=K;j[b[2]]=A;j[b[3]]=A+tf*.15;j[b[4]]=A-U*ANKLE
    return j
def G(V):return np.stack([V[...,2],V[...,1],-V[...,0]],-1)
def mhskel(V):  # V: MakeHuman space already in metres and game axes
    j=np.zeros((23,3));g=lambda b,e='head':J(V,b,e)
    for q in(0,1):
        s='.R' if q else '.L';o=1 if q else -1
        a=(SHR,ELR,HAR,PMR) if q else (SHL,ELL,HAL,PML);j[a[0]]=g('upperarm01'+s);j[a[1]]=g('lowerarm01'+s);j[a[2]]=g('wrist'+s)
        i=g('finger2-1'+s);l=g('finger5-1'+s);m=g('finger3-1'+s);f=n_(m-j[a[2]]);n=n_(cr(l-i,f))*-o   # out of the palm
        j[a[3]]=j[a[2]]+n*.07
        b=(HIPR,KNR,ANR,TOER,SOR) if q else(HIPL,KNL,ANL,TOEL,SOL);j[b[0]]=g('upperleg01'+s);j[b[1]]=g('lowerleg01'+s);j[b[2]]=g('foot'+s);t=(g('toe2-1'+s)+g('toe3-1'+s))*.5;t[1]=j[b[2]][1];j[b[3]]=t;j[b[4]]=j[b[2]]-[0,.07,0]
    j[PELVIS]=(j[HIPL]+j[HIPR])*.5+[0,.03,0];e=(g('eye.L')+g('eye.R'))*.5;j[NECK]=g('neck01')+[.012,0,0];j[HEAD]=[e[0]-.068,e[1]-.002,0];j[LOOK]=j[HEAD]+[.2,0,0]
    j[CHEST]=j[PELVIS]+(j[NECK]-j[PELVIS])*(.36/.498);j[[PELVIS,CHEST,NECK],2]=0
    return j
SEXS={0:.98,1:1.066}
AX={'uarm':(0,1),'farm':(1,2)}
def mats(js,jd,s):  # from a figure with joints js, grown by s, to joints jd: along each limb it is stretched to fit
    A=frames(js);Bf=frames(jd);M=[]
    L=lambda j,a,b:np.linalg.norm(j[a]-j[b])
    for i,n in enumerate(B):
        k=np.array([s,s,s]);r=1 if n[-1]=='R' else 0
        if n[:4]=='uarm':k[1]=L(jd,SHR,ELR)/L(js,SHR,ELR)
        if n[:4]=='farm':k[1]=L(jd,ELR,HAR)/L(js,ELR,HAR)
        if n[:5]=='thigh':k[1]=L(jd,HIPR,KNR)/L(js,HIPR,KNR)
        if n[:4]=='shin':k[1]=L(jd,KNR,ANR)/L(js,KNR,ANR)
        if n in('pelvis','spine','chest'):k[1]=L(jd,PELVIS,NECK)/L(js,PELVIS,NECK);k[2]*={'chest':.96,'spine':.98}.get(n,1) if s<1 else 1
        if n=='neck':k[1]=L(jd,NECK,HEAD)/L(js,NECK,HEAD)
        M.append(Bf[i]@np.diag([*k,1])@np.linalg.inv(A[i]))
    return np.array(M)
def weights():
    w=json.load(open(mh.R+'/data/rigs/default_weights.mhw'))['weights'];W=np.zeros((13380,len(B)))
    def to(b):
        q=b[-1] if b[-2:] in('.L','.R') else '';c=b[:-2] if q else b
        for p,t in(('pelvis','pelvis'),('root','pelvis'),('spine05','pelvis'),('spine04','spine'),('spine03','spine'),('spine02','chest'),('spine01','chest'),('breast','chest'),('neck','neck'),('clavicle','clav'),('shoulder01','clav'),('upperarm01','uarm'),('upperarm02','uarm2'),('lowerarm01','farm'),('lowerarm02','farm2'),('wrist','hand'),('metacarpal','hand'),('finger','hand'),('upperleg01','thigh'),('upperleg02','thigh2'),('lowerleg','shin'),('foot','foot'),('toe','foot')):
            if c.startswith(p):return t+(q if t not in('pelvis','spine','chest','neck') else '')
        return 'jaw' if c in('jaw',) or c.startswith('tongue') or c in('oris05','oris07') else 'head'
    for b,l in w.items():
        t=to(b)
        if t=='shin':pass
        for i,k in l:
            if i<13380:
                t2='head' if t=='jaw' else t
                if b.startswith('shoulder01'):W[i,BI[t2]]+=k*.45;W[i,BI['uarm'+b[-1]]]+=k*.55
                else:W[i,BI[t2]]+=k
    W/=W.sum(1,keepdims=True)+1e-9;return smooth(W)
def smooth(W,n=6):  # over the arm pits and hips the borders are too hard for arms that hang
    e=set()
    for f,g in zip(mh.base()[2],mh.base()[4]):
        if g=='body':
            for a,b in zip(f,f[1:]+f[:1]):e.add((a,b));e.add((b,a))
    e=np.array(sorted(e));c=np.bincount(e[:,0],minlength=13380)[:,None]+1e-9
    lim=(W[:,BI['head']]+W[:,BI['handL']]+W[:,BI['handR']]<.02)[:,None]*.6
    for _ in range(n):
        A=np.zeros_like(W);np.add.at(A,e[:,0],W[e[:,1]]);W=W*(1-lim)+A/c*lim
    return W/W.sum(1,keepdims=True)
def skin(V,W,M):
    H=np.c_[V,np.ones(len(V))];return settle(np.einsum('vb,bij,vj->vi',W,M,H)[:,:3])
def settle(P):  # an arm let down takes the muscle over its joint with it: less high, less wide than turned bones make it
    P=P.copy();y=P[:,1]-1.366;a=np.abs(P[:,2])-.170;g=np.exp(-((y-.02)/.075)**2-(a/.085)**2);P[:,1]-=g*.30*np.maximum(0,y+.005);P[:,2]-=np.sign(P[:,2])*g*.26*np.maximum(0,a+.01);return P
