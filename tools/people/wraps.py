# Cloth over head, neck and shoulders: a hijab, a hood that hangs down, a scarf. The first two start from the body itself, ironed smooth
def surface(mask,out,iron,F_=None):  # that much of the body, smoothed until nothing of ears or chin is left, and moved out
    ix,F,T=cut(mask);V=Pm[ix].copy();e=set()
    for f in F:
        for a,b in zip(f,f[1:]+f[:1]):e.add((a,b));e.add((b,a))
    e=np.array(sorted(e));n=np.bincount(e[:,0],minlength=len(V))[:,None];L_=c.loops(F);edge=np.zeros(len(V),bool)
    for l in L_:edge[l]=True
    for k in range(iron):
        A=np.zeros_like(V);np.add.at(A,e[:,0],V[e[:,1]]);A/=n
        if edge.any():
            B_=V.copy()
            for l in L_:l=np.array(l);B_[l]=.5*V[l]+.25*(np.roll(V[l],1,0)+np.roll(V[l],-1,0))
            A[edge]=B_[edge]
        V=V+.6*(A-V)
    return ix,V+nor(V,weld(F,F)[0])*out,F,T
hx,hy,hz_=Pm[:13380,0]-j[rig.HEAD][0],Pm[:13380,1]-j[rig.HEAD][1],np.abs(Pm[:13380,2])
SKULL=j[rig.HEAD]+np.array([-.012,.02,0])
def shell(rows,cols,ring0,down,wide):pass
def loft(prof,n=56):  # rings round the neck: each a height in front and behind, and how far it goes ahead, back and aside
    a=np.linspace(0,2*np.pi,n,endpoint=False);R=[]
    for yf,yb,xf,xb,z_ in prof:
        co,si=np.cos(a),np.sin(a);R.append(np.stack([.020+np.where(co>0,xf,xb)*co,yb+(yf-yb)*(.5+.5*co),z_*si],1))
    return np.array(R)
def tubew(V):  # follows chest and neck, and the head higher up
    y_=V[:,1];w=np.zeros((len(V),len(rig.B)));k=np.clip((y_-1.42)/.07,0,1);h_=np.clip((y_-1.50)/.05,0,1);w[:,BI['chest']]=1-k;w[:,BI['neck']]=k*(1-h_);w[:,BI['head']]=k*h_;return w
# the head scarf: a cap over skull and nape, and a collar of cloth under the chin that spreads on the shoulders
def scarfhead():
    n=60;rows=24;a=np.linspace(0,2*np.pi,n,endpoint=False);R=[]
    # around the vertical axis: at each height the cloth goes all the way round, except where the face looks out
    ys=np.r_[np.linspace(1.345,1.44,7),np.linspace(1.455,1.735,rows-5)];
    for y0 in ys:
        co,si=np.cos(a),np.sin(a)
        if y0<1.502:
            t=min(1,(y0-1.345)/(1.45-1.345));up2=np.clip((y0-1.45)/.052,0,1);rx=.090*(1-t)**.85+.086+.012*up2;rz=.108*(1-t)**.8+.080+.004*up2;xb=.062*(1-t)**.9+.092+.004*up2;R.append(np.stack([.018+np.where(co>0,rx,xb)*co,y0+0*a-.03*(1-t)*co,rz*si],1))
        else:
            q=np.stack([co,np.full(n,0.),si],1);e=np.clip((y0-SKULL[1])/.125,-.999,.999);d=np.stack([co*np.sqrt(1-e*e),np.full(n,e),si*np.sqrt(1-e*e)],1);r=reach(d,.96);R.append(SKULL+d*(np.maximum(r,.075)+.011)[:,None])
    return np.array(R)
SH=scarfhead();SH=np.array(SH)
for _ in range(3):SH[1:-1]=.5*SH[1:-1]+.25*(SH[2:]+SH[:-2])
gv,gf,gu,gt=grid(SH);rel=gv-j[rig.HEAD];face_=(rel[:,0]>.018)&(((rel[:,1]+.022)/np.where(rel[:,1]>-.022,.078,.086))**2+(rel[:,2]/.066)**2<1)
rng2=np.random.default_rng(3);ph=np.arctan2(gv[:,2],gv[:,0]);fold=np.sin(ph*7+gv[:,1]*38+1.5*np.sin(ph*2+gv[:,1]*20))*.5+np.sin(ph*13-gv[:,1]*61)*.3;amt=np.clip((1.52-gv[:,1])/.06,0,1);gn=nor(gv,weld(gf,gt)[0]);gv=gv+gn*(fold*amt*.0085)[:,None]
kp=[k for k,f in enumerate(gf) if not face_[f].any()];hf_=[gf[k] for k in kp];ht=[gt[k] for k in kp]
# the edge round the face: onto one smooth line, close to the skin
el=lambda y_,z_:np.sqrt(((y_+.022)/np.where(y_>-.022,.080,.090))**2+(z_/.068)**2)
fs=Pm[:13380][HEADW>.6]-j[rig.HEAD];fs=fs[fs[:,0]>.0];ft_=cKDTree(fs[:,1:])
for l in c.loops(hf_):
    if gv[l,1].mean()>1.45 and gv[l,0].mean()>.05:
        r_=gv[l]-j[rig.HEAD];k=1/el(r_[:,1],r_[:,2]);yy=(r_[:,1]+.022)*k-.022;zz=r_[:,2]*k;d_,i_=ft_.query(np.stack([yy,zz],1),6);xx=np.where(d_<.012,fs[i_,0],-1).max(1);xx=np.where(xx>0,xx,.03)+.004;gv[l]=np.stack([xx,yy,zz],1)+j[rig.HEAD]
        ring=set(l)
fix=np.zeros(len(gv),bool);fix[list(ring)]=True;e_=np.array([(a_,b_) for f in hf_ for a_,b_ in zip(f,f[1:]+f[:1])]);e_=np.concatenate([e_,e_[:,::-1]]);cn=np.bincount(e_[:,0],minlength=len(gv))[:,None]+1e-9;near_=np.exp(-(cKDTree(gv[list(ring)]).query(gv)[0]/.03)**2)[:,None]
for _ in range(12):A_=np.zeros_like(gv);np.add.at(A_,e_[:,0],gv[e_[:,1]]);A_=np.where(cn>.5,A_/cn,gv);gv=np.where(fix[:,None],gv,gv+(A_-gv)*.6*near_)
def lies(V,F,gap,below=1.46):  # on the shoulders, over what is worn there
    q=c.clear(V,F,0,gap,10);k=np.clip((below-V[:,1])/.03,0,1)[:,None];return V*(1-k)+q*k
q4=[f if len(f)==4 else [*f,f[-1]] for f in hf_];gv=lies(gv,q4,.024,1.435);hat('hijab',(gv,hf_,gu,ht),[5200,1500,420,110],tubew(gv),deltas=HS+('heavy','thin'))
# a scarf wound twice and tucked in, one end down the front
S1=loft([(1.415,1.445,.118,.080,.110),(1.420,1.452,.134,.096,.126),(1.440,1.470,.138,.100,.128),(1.462,1.490,.128,.094,.118),(1.480,1.508,.108,.082,.100),(1.488,1.514,.090,.068,.084),(1.480,1.505,.078,.058,.072)],72)
def crump(V,k,seed):
    n=nor(V,weld(gg[1],gg[3])[0]);p=np.arctan2(V[:,2],V[:,0]-.02);h=np.sin(p*5+V[:,1]*120+2*np.sin(p*2+seed))*.6+np.sin(p*11+V[:,1]*70+seed)*.4;return V+n*(h*k)[:,None]
def fine(P,k):  # more rows and columns between
    from scipy.interpolate import CubicSpline
    t=np.linspace(0,1,len(P));return CubicSpline(t,P,axis=0)(np.linspace(0,1,k))
S1=fine(S1,20);gg=grid(S1);sv=lies(crump(gg[0],.0055,1.),gg[1],.036,1.47)
tail=np.zeros((22,9,3))
for i in range(22):
    t=i/21
    for k in range(9):
        s=k/8-.5;tail[i,k]=[.158-.012*np.cos(s*3.1)*0+.010*np.sin(s*9+1)+.012*t-.02*t*t,1.455-.40*t,.030+s*.135*(.62+.38*t)+.012*t]
tg=grid(tail,False,True);tg=(lies(tg[0],tg[1],.052,1.6),*tg[1:]);J_=join((sv,gg[1],gg[2],gg[3]),tg);w=tubew(J_[0]);w[len(sv):]=0;w[len(sv):,BI['chest']]=1;hat('scarf',J_,[4200,1200,360,90],w,deltas=('fem','heavy','thin'))
# the hood of a sweater, down on the back
H1=loft([(1.452,1.478,.076,.062,.074),(1.440,1.500,.092,.084,.092),(1.428,1.512,.104,.108,.108),(1.420,1.500,.108,.134,.122),(1.414,1.470,.106,.150,.128),(1.412,1.435,.100,.148,.122),(1.410,1.402,.092,.128,.104)],64)
H1=fine(H1,18);gg=grid(H1);hv_=lies(crump(gg[0],.0035,2.),gg[1],.020,1.47);hat('hood',(hv_,gg[1],gg[2],gg[3]),[2600,800,260,70],tubew(hv_),deltas=('fem','heavy','thin'))
