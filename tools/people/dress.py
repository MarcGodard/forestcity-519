# Clothes as the drape left them, shoes and hair
def hems(Y,F):  # which border is near: 1 neck, 2 hem, 3 cuffs; and how far, millimetres
    L=c.loops(F);z=np.zeros(len(Y));best=np.full(len(Y),1e9)
    for l in L:
        p=Y[l];me=p.mean(0)
        if len(l)<10:continue
        kind=3 if abs(me[2])>.05 else 1 if me[1]>1.2 else 2;d=cKDTree(p).query(Y)[0];q=d<best;best[q]=d[q];z[q]=kind
    return z,best
def hems_all(Y,F):  # how far every corner is from the nearest border
    b=np.unique(np.concatenate([np.array(l) for l in c.loops(F)] or [np.array([0])]));return cKDTree(Y[b]).query(Y)[0]
def brow(X,F):  # millimetres to a border, only along the line of the forehead and the temples: cards end all over the crown
    p=X-j[rig.HEAD];x,y,az=p[:,0],p[:,1],abs(p[:,2]);hl=np.interp(az,[0,.028,.048,.060,.068,.076],[.066,.068,.058,.034,.004,-.006])
    d=np.minimum(63,hems_all(X,F)*1000);off=np.maximum(abs(y-hl)-.012,0)*1000*4+np.maximum(.012-x,0)*3000+np.maximum(az-.058,0)*4000;return np.minimum(63,d+off)
def trims(n,p):  # relief in metres and marks, by the place on the body: x ahead, y up, z right. mark .25 seam, .5 button or snap, .75 zip
    x,y,z=p[...,0],p[...,1],p[...,2];h=np.zeros(x.shape);k=np.zeros(x.shape);fr=x>.01;az=abs(z)
    def seam(d,w=.0012,dep=.0010,on=1):
        nonlocal h,k;w=max(w,.0021);e=np.exp(-(d/w)**2)*on;   # a point of the map is 2.5 mm
        h-=dep*e;k=np.maximum(k,.25*(e>.45))
    def button(yy,zz,r=.0052,on=1):
        nonlocal h,k;r=max(r,.0068);d=np.hypot(y-yy,z-zz);q=(d<r)&fr&(on>0);h+=np.where(q,.0016,0);k=np.where(q,.5,k)
    def patch(y0,y1,z0,z1,dep=.0016,on=None):
        nonlocal h;on=fr if on is None else on;d=np.maximum(np.maximum(y0-y,y-y1),np.maximum(z0-az,az-z1));e=np.clip(.5-d/.0016,0,1)*on;h+=dep*e;seam(d+.003,.0008,.0005,on)
    if 'shirt' in n or 'open' in n:
        e=np.clip(.5-(az-.015)/.0012,0,1)*fr*(y<1.44);h+=.0012*e;seam(az-.0125,.0007,.0004,fr*(y<1.44))
        for i in range(8):button(1.395-.082*i,.001)
        if n[0]=='m':patch(1.205,1.315,.050,.140,.0032,fr&(z<0));seam(y-1.297,.0021,.0014,fr*(z<-.050)*(z>-.140))
    if 'hoodie' in n:  # the pouch in front, open at its slanted sides
        hw=np.interp(y,[.930,1.010,1.095],[.150,.150,.095]);d=np.maximum(np.maximum(.930-y,y-1.095),az-hw);h+=.0050*np.clip(.5-d/.003,0,1)*fr;seam(d+.004,.0021,.0010,fr);slit=(y>1.010)*(y<1.095)*fr;k=np.where((np.abs(az-hw)<.0045)*slit>0,.36,k);h-=.004*np.exp(-((az-hw)/.004)**2)*slit
    if any(q in n for q in('tee','shirt','sweater','hoodie','open')):  # soft folds: drawn from under the arms across, and gathered at the waist
        dz=az-.165;dy=y-1.275;r=np.hypot(dy,dz);a=np.arctan2(dy,-dz);am=.0042 if 'tee' in n else .0052;no=np.sin(z*23+y*9)+.6*np.sin(z*41-y*17+1.3)
        h+=am*np.exp(-((r-.075)/.055)**2)*np.sin(a*8.5+no*.9)*(az<.19);sd=np.clip((az-.035)/.07,0,1);h+=am*1.05*np.exp(-((y-1.005)/.075)**2)*np.sin((y-.55*(az-.1))*88+no*1.3)*sd
        h+=am*.55*np.exp(-((y-1.13)/.10)**2)*np.sin((y+.9*az*np.sign(z+.02))*52+no*1.6)*np.clip(az/.05,.25,1)
    if 'jean' in n or 'trous' in n:
        top_=1.0;seam(z,.0010,.0010,(y>.86));legs=np.where(z>0,1,-1)
        d=np.hypot((y-(.985 if n[0]=='m' else 1.0)),(az-.155))-.075;seam(d,.0011,.0012,fr*(y>.86)*(az<.16))
        if 'jean' in n:
            seam(d+.006,.0007,.0005,fr*(y>.86)*(az<.16));patch(.80,.93,.035,.125,.0020,(x<-.02));seam(np.where(fr,z-.022*np.clip((y-.90)*20,0,1),1),.0009,.0007,(y>.89))
        else:seam(az-.098,.0010,-.0008,(y<.80)&(fr|(x<-.02)))
    if 'parka' in n or 'puffer' in n:
        seam(az-.0225,.0012,.0016,fr);h+=.0026*np.clip(.5-(az-.022)/.0016,0,1)*fr;
        if 'parka' in n:
            patch(.99,1.14,.055,.155,.0045)
            for i in range(5):button(1.42-.10*i,.014,.0065)
        else:
            b_,q=rolls(p);on=np.clip((1.45-y)/.03,0,1);z_=np.clip((az-.026)/.012,0,1)*fr+(1-fr);h+=.0135*b_**.60*on*z_;h-=.003*np.exp(-(q/.004)**2)*on;k=np.where((az<.0048)&fr,.75,k)
    if 'coat' in n:
        seam(np.where(fr,z-.045,1),.0012,.0022,y>-1);h+=.0022*np.clip(.5-(z-.045)/.0016,0,1)*fr*(z>-.1)*0
        for i in range(4):button(1.32-.13*i,.030,.0095);button(1.32-.13*i,-.045,.0095)
        seam(y-1.0-(az-.10)*.18,.0012,.0024,fr*(az>.05)*(az<.15))
    return h,k
def evened(Y,F,fem):  # the pieces of the women's clothes come with more form on the chest than cloth has: ironed out
    if not fem:return Y
    i,_=mh.soft_();core=P0[1][np.array(sorted(set(mh.target('breast/nipple-size-incr')[0].tolist())))];tips=np.array([core[core[:,2]<0].mean(0),core[core[:,2]>0].mean(0)])
    d=np.minimum(np.linalg.norm(Y-tips[0],axis=1),np.linalg.norm(Y-tips[1],axis=1));k=np.clip((.050-d)/.022,0,1)[:,None];f=np.array(F);e=np.concatenate([f[:,[0,1]],f[:,[1,2]],f[:,[2,0]]]);e=np.concatenate([e,e[:,::-1]]);n=np.maximum(1,np.bincount(e[:,0],minlength=len(Y)))[:,None]
    for _ in range(90):A=np.zeros_like(Y);np.add.at(A,e[:,0],Y[e[:,1]]);Y=Y+k*.7*(A/n-Y)
    return Y
def ironed(Y,F,times=40):  # the small folds of the drape out, size kept, borders stay on their line
    f=np.array(F);e=np.concatenate([f[:,[0,1]],f[:,[1,2]],f[:,[2,0]]]);e=np.concatenate([e,e[:,::-1]]);b=np.zeros(len(Y),bool)
    for l in c.loops([list(q) for q in F]):b[np.array(l)]=True
    e=e[~b[e[:,0]]|b[e[:,1]]];n=np.maximum(1,np.bincount(e[:,0],minlength=len(Y)))[:,None];has=np.bincount(e[:,0],minlength=len(Y))>0
    for k in range(times*2):A=np.zeros_like(Y);np.add.at(A,e[:,0],Y[e[:,1]]);Y=Y+np.where(has[:,None],(.60 if k%2==0 else -.61)*(A/n-Y),0)
    return Y
def rolls(Y):  # filled with down: 0 at the seams that run level round trunk and sleeves, 1 between them; and how near the armhole
    j_=rig.stand(False);p=np.stack([Y[...,0],Y[...,1],np.abs(Y[...,2])],-1);a=j_[rig.SHR];d=rig.n_(j_[rig.HAR]-a);t=(p-a)@d
    hole=np.interp(Y[...,1],[1.0,1.25,1.36,1.46],[.215,.175,.165,.150]);q=np.where(t>-.03,np.abs(Y[...,2])-hole,-1);s=np.where(q>0,t,Y[...,1]);return np.abs(np.sin(np.pi*s/.074)),np.abs(q)
METRE={}
def garment_part(n,want,deltas=('heavy','thin','musc','old')):
    src=n.replace('puffer','parka').replace('hoodie','sweater');g=pickle.load(open(mh.R+f'/sim/{src}.g','rb'));f=mh.R+f'/sim/{src}.npy';Y2=np.load(f) if os.path.exists(f) else g['Y2'];Y2=Y2 if g.get('settled') else rig.settle(Y2);fem=g['fem'];n1=len(g['Y1']);F2,T2=weld(g['F2'],g['T2']);
    if 'jean' not in n and 'trous' not in n and 'skirt' not in n:Y2=evened(Y2,F2,fem)
    if 'jean' in n or 'trous' in n:Y2=ironed(Y2,F2,9)
    if 'parka' in n or 'coat' in n:Y2=ironed(Y2,F2,16 if 'parka' in n else 6)   # stiff cloth: long folds, no crumple
    if 'puffer' in n:
        Y2=ironed(Y2,F2);Y2=Y2+nor(Y2,F2)*.009*np.clip((1.47-Y2[:,1])/.03,0,1)[:,None]
    Y=Y2[:n1].copy();F1,T1=weld(g['F1'],g['T1'])
    # the level that is drawn takes the mean of what is round each corner
    nb=c.catmull.__name__ and None;N2=nor(Y2,F2);w=g['w1'].copy();low=Y[:,1];wide=n[2:] in('skirt','coat','parka','puffer','tee','shirt','sweater','open','hoodie')
    if wide:
        a=np.clip((.955-low)/.10,0,1);a=a*a*(3-2*a);zz=np.clip(.5+Y[:,2]/.17,0,1);zz=zz*zz*(3-2*zz);v=np.zeros_like(w);v[:,BI['thighL']]=(1-zz);v[:,BI['thighR']]=zz
        kn=np.clip((.60-low)/.15,0,1)[:,None];hand=(w[:,[BI[q+s] for q in('uarm','uarm2','farm','farm2','hand') for s in 'LR']].sum(1)>.3);a=np.where(hand,0,a)*(.85 if 'skirt' in n or 'coat' in n else .6);w=w*(1-a[:,None])+v*a[:,None]
    if 'puffer' in n:b_,_=rolls(Y);Y=Y+N2[:n1]*(.0045*(b_**2-.5)*np.clip((1.45-Y[:,1])/.05,0,1))[:,None]   # the rest of the roll is in the map
    o2=opened(Y2,N2,Y2[F2],72,.10)   # not the body: it is not there
    UV=np.concatenate([g['UV2']]);uy=np.abs(np.corrcoef(np.c_[UV[T2].mean(1),Y2[F2].mean(1)[:,1]][np.abs(Y2[F2].mean(1)[:,2])<.14].T))
    if uy[0,2]>uy[1,2]:UV=UV[:,::-1].copy();g['UV1']=g['UV1'][:,::-1].copy()
    lo=UV[np.unique(T2)].min(0);sz=(UV[np.unique(T2)].max(0)-lo).max();UV=(UV-lo)/sz*.984+.008;UV1=(g['UV1']-lo)/sz*.984+.008
    ar=np.linalg.norm(np.cross(Y2[F2[:,1]]-Y2[F2[:,0]],Y2[F2[:,2]]-Y2[F2[:,0]]),axis=1).sum();q=UV[T2];au=np.abs((q[:,1,0]-q[:,0,0])*(q[:,2,1]-q[:,0,1])-(q[:,1,1]-q[:,0,1])*(q[:,2,0]-q[:,0,0])).sum();metre=(ar/au)**.5
    S=512;hi,hit=raster(S,UV,T2,np.c_[N2,o2,Y2 if 'puffer' in n or 'parka' in n else g['Y2'],hems(Y2,g['F2'])[1],hems(Y2,g['F2'])[0]][F2])
    N1=nor(Y,F1)
    # tangents of the drawn mesh, as the shader finds them
    q=UV1[T1];e1=Y[F1[:,1]]-Y[F1[:,0]];e2=Y[F1[:,2]]-Y[F1[:,0]];du=q[:,1]-q[:,0];dv=q[:,2]-q[:,0];de=du[:,0]*dv[:,1]-du[:,1]*dv[:,0];de=np.where(np.abs(de)<1e-12,1e-12,de);t=(e1*dv[:,1:]-e2*du[:,1:])/de[:,None];b=(e2*du[:,:1]-e1*dv[:,:1])/de[:,None]
    vals=np.concatenate([N1[F1],np.repeat(t[:,None],3,1),np.repeat(b[:,None],3,1)],2);lo_,h1=raster(S,UV1,T1,vals);un=lambda v:v/(np.linalg.norm(v,axis=-1,keepdims=True)+1e-9)
    n_=un(lo_[...,:3]);tt=lo_[...,3:6];tt=un(tt-n_*(tt*n_).sum(-1,keepdims=True));bb=lo_[...,6:9];bb=un(bb-n_*(bb*n_).sum(-1,keepdims=True));nh=un(hi[...,:3])
    r=np.stack([(nh*tt).sum(-1),(nh*bb).sum(-1)],-1);r[~(hit&h1)]=0;r=r*1.35
    h,k=trims(n,hi[...,4:7]);hd,hk=hi[...,7]*1000,hi[...,8];at=17 if 'jean' in n else 21;hm=(np.abs(hd-at)<1.0)*('skirt' not in n);k=np.where((hm>0)&(k<.1),.25,k);h-=.0007*np.exp(-((hd-at)/1.6)**2);k=np.where((hd<np.where(hk<1.5,24,52))&(('sweater' in n)|('hoodie' in n)),.97,k);h-=.0035*np.exp(-((hd-np.where(hk<1.5,24,52))/3.)**2)*(('sweater' in n)|('hoodie' in n));h[~hit]=0;gy,gx=np.gradient(gaussian_filter(h,.6));r[...,0]-=gx*S/metre;r[...,1]-=gy*S/metre
    if 'puffer' in n:b_,_=rolls(hi[...,4:7]);hi[...,3]*=1-.55*np.exp(-(b_/.24)**2)*np.clip((1.45-hi[...,5])/.03,0,1)
    im=np.concatenate([np.clip(r,-.95,.95)*.5+.5,hi[...,3:4],k[...,None]],-1);im,_=fill(im,hit,10);ti=tex(n,im,2.5)
    zk,zd=hems(Y,g['F1']);zone=np.full(len(Y),63.)
    dl,_,_=follow(Y,fem,deltas,14,.02)
    # pressed flat where the drape is noisier than the coarse mesh can hold
    if 'hoodie' in n:METRE[n]=metre;return   # the sweater with another map
    p=part(n,Y,g['F1'],g['T1'],UV1,w,dl,want,None,o2[:n1],zone,tex=ti,kind=4);p['metre']=metre;return p
for n in [*c.P,'m_puffer','f_puffer','m_hoodie','f_hoodie']:garment_part(n,[5200,1500,440,120] if 'jean' in n or 'trous' in n or 'skirt' in n else [6200,1900,560,150])
def still(n,fem,src,root,want,second=None,grow=0,deltas=('heavy','thin','musc','old')):  # tailored things that need no drape. second: uv patches of another colour, their zone is 128 and up
    q,ix,F,T=c.piece(src,root);V0,V,o,M,B=c.body(fem);X=rig.G(q.fit(V0)*.1)[ix];X[:,1]-=o;w=c.bind(X,V)
    F=[list(map(int,f)) if len(f)==4 else list(map(int,[*f,f[-1]])) for f in F];T=[list(t) if len(t)==4 else [*t,t[-1]] for t in T]
    if grow:X=X+c.normals(X,F)*grow
    Y=rig.skin(X,w,M);from comp import comps
    if fem and 'suit' not in n:Y=evened(Y,weld(F,T)[0],1)
    low=Y[:,1];a=np.clip((.955-low)/.10,0,1);zz=np.clip(.5+Y[:,2]/.17,0,1);v=np.zeros_like(w);v[:,BI['thighL']]=1-zz;v[:,BI['thighR']]=zz;hand=(w[:,[BI[q_+s_] for q_ in('uarm','uarm2','farm','farm2','hand') for s_ in 'LR']].sum(1)>.3);a=np.where(hand,0,a)*.6;w=w*(1-a[:,None])+v*a[:,None]
    ft,tt=weld(F,T);zk,zd=hems(Y,F);zone=np.full(len(Y),62.)
    if second:
        u=comps(len(q.VT),T);sel=second(np.array([[*Y[f].mean(0),u[t[0]]] for f,t in zip(F,T)]));vs=np.zeros(len(Y))
        for f,k in zip(F,sel):
            if k:vs[f]=k
        zone=np.where(vs>0,127+vs,zone)
    occ=Y[ft];o2=opened(Y,nor(Y,ft),occ,72,.08)
    UV=q.VT.copy();ut=np.unique(tt);lo=UV[ut].min(0);sz=(UV[ut].max(0)-lo).max();UV=(UV-lo)/sz*.984+.008
    ar=np.linalg.norm(np.cross(Y[ft[:,1]]-Y[ft[:,0]],Y[ft[:,2]]-Y[ft[:,0]]),axis=1).sum();e=UV[tt];au=np.abs((e[:,1,0]-e[:,0,0])*(e[:,2,1]-e[:,0,1])-(e[:,1,1]-e[:,0,1])*(e[:,2,0]-e[:,0,0])).sum()
    S=512;aom,hit=raster(S,UV,tt,o2[ft][...,None]);nm=glob.glob(mh.R+f'/pack/clothes/{src}/*_normal.png');r=np.full((S,S,2),.5)
    if nm:
        a_=np.asarray(Image.open(nm[0]).convert('RGB').resize((2048,2048),Image.BOX),float)/255;yy,xx=np.meshgrid((np.arange(S)+.5)/S,(np.arange(S)+.5)/S,indexing='ij');uu=(xx-.008)/.984*sz+lo[0];vv=(yy-.008)/.984*sz+lo[1];r=a_[np.clip(((1-vv)*2048).astype(int),0,2047),np.clip((uu*2048).astype(int),0,2047)][...,:2]
    im=np.concatenate([r,aom[...,:1],np.zeros((S,S,1))],-1);im,_=fill(im,hit,10);ti=tex(n,im,1.9);dl,_,_=follow(Y,fem,deltas,14,.02)
    p=part(n,Y,F,T,UV,w,dl,want,None,o2,zone,tex=ti,kind=4);p['metre']=(ar/au)**.5;return p
def suit2(c_):k=np.zeros(len(c_));q=np.isin(c_[:,3],(8521,8499));k[q]=1;k[(c_[:,3]==8521)&(abs(c_[:,2])<.021)&(c_[:,1]<1.425)]=2;return k
for f_,s_ in((0,'m'),(1,'f')):
    still(s_+'_suit',f_,'male_elegantsuit01',7262,[6600,2000,560,150],suit2)
    still(s_+'_jacket',f_,'male_casualsuit05',[917,1630,1350],[6600,3400,1000,200],lambda c_:np.isin(c_[:,3],(2516,2578,2819,2821)).astype(float))
for n,s in(('shoe',('shoes04',0)),('boot',('shoes03',0)),('runner',('shoes01',0))):
    X,F,q,w=c.shoes(s[1],s[0]);from comp import comps
    r=comps(len(X),F);big=np.array([sum(r==v)<200 for v in r]);F=[list(f) for f in F];T=[list(t) for t in q.FT];u=(q.VT-q.VT.min(0))/(q.VT.max(0)-q.VT.min(0)+1e-9)
    X=X.copy();X[:,1]-=X[:,1].min()
    dl,_,_=follow(X,0,('fem','heavy'));zone=np.where(big,2,np.where(X[:,1]<.026,1,0)).astype(float);dl['fem'][:,1]*=.0
    occ=X[weld(F,T)[0]];part(n,X,F,T,u,w,dl,[2600,700,180,60],None,opened(X,nor(X,weld(F,T)[0]),occ,48,.05),zone,tex=255,kind=5)
for n in('short01','short02','short04','afro01','long01','ponytail01'):
    q=mh.Clo(glob.glob(mh.R+f'/pack/hair/{n}/*.mhclo')[0]);V0,V,M,_=zero(0 if n in('short01','short02','short03','short04','afro01') else 1);fem=0 if n in('short01','short02','short03','short04','afro01') else 1
    X=rig.G(q.fit(V0)*.1);X[:,1]-=V0[:13380,1].min()*.1;w=np.eye(len(rig.B))[np.full(len(X),BI['head'])];X=rig.skin(X,w,M)
    lowr=np.clip((1.44-X[:,1])/.12,0,1)[:,None];ch=np.eye(len(rig.B))[np.full(len(X),BI['chest'])];w=w*(1-lowr)+ch*lowr   # long hair lies on the shoulders
    only=np.zeros(19158,bool);only[:13380]=(HEADW>.6)&(P0[fem][:13380,1]>1.45);dl,_,_=follow(X,fem,[k for k in face if k not in('blink','open','smile','purse','browmove','eyefold','eyebag')and k[:3] not in('lip','eye','mou','nos')],12,.02,only)
    dl={k:v for k,v in dl.items() if np.abs(v).max()>.0015};dl['fem']=(D['fem'][0][:1]*0+follow(X,fem,('fem',),12,.02,only)[0]['fem'])*(1 if not fem else 1)
    if fem:X=X-dl['fem']   # kept as on a man, like all that both wear
    a=np.asarray(Image.open(glob.glob(mh.R+f'/pack/hair/{n}/*.png')[0]).convert('RGBA').resize((512,512),Image.LANCZOS),float)[::-1]/255
    if n=='braid01':a[...,3]=np.where(a[...,:3].max(-1)>.06,1,a[...,3]*0)
    lum=a[...,:3]@[.3,.5,.2];al=a[...,3];msk=al>.5;m_=np.median(lum[msk]);lum=lum-(.75*gaussian_filter(np.where(msk.sum(1)>8,(lum*msk).sum(1)/np.maximum(msk.sum(1),1)-m_,0.),4)[:,None] if n=='long01' else 0);lum=np.clip(.5+(lum-m_)/(4*lum[msk].std()+1e-6)*.5*2,0,1);l2,_=fill(lum[...,None],msk,12);ti=tex(n,np.stack([np.where(msk,lum,l2[...,0]),al],-1),3.4)
    f,t=[list(x) for x in q.F],[list(x) for x in q.FT];r=opened(X,nor(X,weld(f,t)[0]),X[weld(f,t)[0]],48,.05);part(n,X,f,t,q.VT%1.0000001,w,dl,[5200,2400,760,200],None,.62+.38*r,(np.full(len(X),63) if n=='long01' else brow(X,f)),tex=ti,kind=6,two=1)

q=mh.Clo(mh.R+'/pack/eyelashes/eyelashes02/eyelashes02.mhclo');V0,V,M,_=zero(0);X=rig.G(q.fit(V0)*.1);X[:,1]-=V0[:13380,1].min()*.1;X=rig.skin(X,np.eye(len(rig.B))[np.full(len(X),BI['head'])],M)
a=np.asarray(Image.open(mh.R+'/pack/eyelashes/eyelashes02/eyelashes02.png').convert('RGBA').resize((512,512),Image.BOX),float)[::-1,:,3]/255
ti=tex('lashes',np.stack([np.full((512,512),.4),np.clip(gaussian_filter(a,.7)*2.2,0,1)],-1),3.)
part('lashes',X,[list(f) for f in q.F],[list(f) for f in q.FT],q.VT,np.eye(len(rig.B))[np.full(len(X),BI['head'])],{n:(both(n,q.I)*q.W[:,:,None]).sum(1) for n in face},[368,200,30,4],tex=ti,kind=6,two=1)
