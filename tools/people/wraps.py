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
S1=loft([(1.395,1.443,.108,.084,.105),(1.399,1.446,.137,.098,.125),
         (1.414,1.451,.145,.101,.130),(1.425,1.462,.139,.096,.124),
         (1.430,1.464,.128,.090,.119),(1.438,1.468,.143,.100,.132),
         (1.451,1.474,.146,.102,.129),(1.466,1.486,.132,.093,.116),
         (1.475,1.497,.110,.080,.105),(1.482,1.510,.094,.073,.090),
         (1.475,1.505,.077,.063,.072)],64)
def crump(V,k,seed):
    n=nor(V,weld(gg[1],gg[3])[0]);p=np.arctan2(V[:,2],V[:,0]-.02);h=np.sin(p*5+V[:,1]*120+2*np.sin(p*2+seed))*.6+np.sin(p*11+V[:,1]*70+seed)*.4;return V+n*(h*k)[:,None]
def fine(P,k):  # more rows and columns between
    from scipy.interpolate import CubicSpline
    t=np.linspace(0,1,len(P));return CubicSpline(t,P,axis=0)(np.linspace(0,1,k))
S1=fine(S1,24)
ang=np.linspace(0,2*np.pi,S1.shape[1],endpoint=False)
S1[:,:,1]+=.012*np.sin(ang*2+np.linspace(-1,1,len(S1))[:,None])
gg=grid(S1)
sv=lies(crump(gg[0],.0045,1.),gg[1],.032,1.47)
def knotted():
    # The end narrows where it passes through the loop, and spreads towards the fringe.
    t,z=np.meshgrid(np.linspace(0,1,26),np.linspace(-1,1,17),indexing='ij')
    width=.037+.028*arms.smooth(.05,.56,t)
    roll=.007*np.sin(7.5*z+3*t)+.004*np.cos(10*z-t)
    x=.139+.047*arms.smooth(.01,.28,t)+roll+.008*np.sin(8*t+z)
    y=1.45-.422*t+.012*z*t+.004*np.sin(z*3)*t
    tail=np.stack([x,y,.021+z*width+.014*np.sin(4*t)],2)
    end=grid(tail,False,True)
    end=(lies(end[0],end[1],.043,1.40),*end[1:])
    # Each tassel shares its root position with the hem.
    tassels=[]
    for k,q in enumerate(end[0][-17:]):
        u=np.linspace(0,1,4)
        length=.027+.007*np.sin(k*37)
        pts=q+np.stack([.004*np.sin(2*u+k),.003-u*length,.005*u*np.sin(k*7)],1)
        tassels.append(grid(pts[:,None,:]+np.array([[0,0,-.0026],[.0017,0,0],[0,0,.0026]]),False,True))
    g=join((sv,gg[1],gg[2],gg[3]),end,join(*tassels))
    u=g[2]
    u[len(gg[2])+len(end[2]):]=0
    w=tubew(g[0])
    w[len(sv):]=0
    w[len(sv):,BI['chest']]=1
    zone=np.full(len(w),63.)
    zone[len(sv):]=80
    zone[len(sv)+len(end[0]):]=96
    hat('scarf',g,[3980,1150,360,90],w,zone,deltas=('fem','heavy','thin'))
knotted()
# A folded hood, rolled to the outside at the drawstring channel.
def hood():
    # Height at the front, shoulder and back, then front, side and rear radii.
    profile=np.array([
        [1401,1462,1462, 65, 60, 58],
        [1416,1483,1480, 75, 77, 72],
        [1427,1490,1490, 83, 89, 95],
        [1426,1493,1495, 90, 95,116],
        [1421,1493,1497, 96, 99,130],
        [1417,1489,1491, 98,102,139],
        [1410,1480,1479, 96,104,149],
        [1408,1478,1474, 95,103,146],
        [1405,1476,1470, 96,105,148],
        [1393,1467,1453, 92,113,161],
        [1386,1465,1438, 86,116,159],
        [1380,1460,1427, 80,112,148],
        [1377,1457,1402, 77,106,151],
        [1374,1451,1361, 74,102,155],
        [1373,1446,1314, 71, 99,145],
        [1374,1440,1281, 70, 94,137],
        [1380,1437,1271, 70, 91,132],
        [1381,1437,1275, 69, 90,115],
        [1385,1437,1290, 68, 87,108],
        [1392,1440,1330, 66, 83, 99],
        [1399,1446,1406, 65, 74, 82],
        [1401,1462,1462, 65, 60, 58]],float)
    a=np.linspace(-.17,np.pi*2+.14,61)
    co,si=np.cos(a),np.sin(a)
    rows=[]
    for k,(front,side,back,xf,rz,xb) in enumerate(profile):
        fall=arms.smooth(9,16,k)
        y=side+(front-side)*np.maximum(0,co)**2.5+(back-side)*np.maximum(0,-co)**(1.6+fall)
        y+=5*np.sin(a*4+.19*k)+3*np.sin(a*7-.38*k)+4*np.sin(a*2)
        fold=arms.smooth(0,6,k)*arms.smooth(21,16,k)
        r=fold*(3*np.sin(7*a+k*.37)+2*np.sin(12*a-k*.49))
        # One tab crosses the other at the centre of the V.
        tab=arms.smooth(.63,0,a)
        rear=np.maximum(0,-co)**2*arms.smooth(8,14,k)
        r+=rear*(6*np.sin(a*13+.27*k)+4*np.sin(a*7-.46*k))
        x=20+co*(np.where(co>0,xf,xb)+r)+tab*7
        y-=tab*7
        y+=10*np.abs(si)*np.maximum(0,co)
        z=(rz+r)*si
        rows.append(np.stack([x,y,z],1))
    rows[-1]=rows[0]
    V,F,U,T=grid(np.array(rows)*.001,False,True)
    # Close each tab through the thickness of the turned fabric.
    for k in (0,60):
        edge=[k+61*i for i in range(len(rows)-1)]
        uv=[k+62*i for i in range(len(rows)-1)]
        if k==0:edge.reverse();uv.reverse()
        for i in range(1,len(edge)-1):
            F.append([edge[0],edge[i],edge[i+1]])
            T.append([uv[0],uv[i],uv[i+1]])
    # Keep the lower edge in the sweater, including on a raised shoulder.
    w=tubew(V)
    side=arms.smooth(.062,.116,abs(V[:,2]))*.28
    w*=1-side[:,None]
    w[:,BI['clavL']]=side*(V[:,2]<0)
    w[:,BI['clavR']]=side*(V[:,2]>=0)
    p=hat('hood',(V,F,U,T),[2600,850,260,70],w,deltas=('fem','heavy','thin'))
    # Two rows of stitching along the channel, a raised seam over the back.
    metre=p['metre']
    x,y=np.meshgrid(((np.arange(512)+.5)/512-.01)*metre,((np.arange(512)+.5)/512-.01)*metre)
    line=y-U[7*62,1]
    back=x-U[30,0]
    d=np.minimum(abs(line),abs(line+.005))
    ridge=.0017*np.exp(-(back/.0035)**2)*arms.smooth(.031,.065,y)
    h=ridge-.00064*np.exp(-(d/.0015)**2)
    gy,gx=np.gradient(h*512/metre)
    ao=1-.17*np.exp(-(d/.0019)**2)-.12*np.exp(-((abs(back)-.003)/.002)**2)
    p['tex']=tex('channel',np.stack([.5-.5*gx,.5-.5*gy,ao,.25*np.exp(-(d/.001)**2)],-1),metre)
hood()
