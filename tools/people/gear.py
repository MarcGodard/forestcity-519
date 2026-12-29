# Things worn over clothes. All of them are laid on the plain man, and follow the shapes of a body like the clothes do
BT=cKDTree(P0[0][:13380]);BFt=weld([a for a,_ in BODYF],[b for _,b in BODYF])[0];BN=nor(P0[0],BFt)
trunk=(W[:,[BI[q+k] for q in('uarm','uarm2','farm','farm2','hand') for k in 'LR']].sum(1)<.3)&(HEADW<.3);TT=np.flatnonzero(trunk);TKD=cKDTree(P0[0][TT])
def around(y,a,gap,wide=.022):  # a point on the trunk at that height, a round it: 0 ahead, pi/2 to his right
    c_=np.array([.0,0,0]);d=np.array([np.cos(a),0,np.sin(a)]);q=P0[0][TT];q=q[np.abs(q[:,1]-y)<wide];return np.array([0,y,0])+d*((q@d).max()+gap)
def hoop(y0,y1,gap,rows=4,cols=56,thick=.004):
    a=np.linspace(0,2*np.pi,cols,endpoint=False);R=[[around((y0+y1)/2,t,gap)*[1,0,1]+[0,y,0] for t in a] for y in np.linspace(y0,y1,rows)];R=np.array(R);inn=R*[1,1,1];s=1-thick/np.hypot(R[...,0],R[...,2]);inn=R*np.stack([s,np.ones_like(s),s],-1);return np.concatenate([inn[:1],R,inn[-1:]],0)
def rbox(c_,h,x=(1,0,0),y=(0,1,0),r=.25,n=3):  # a box with soft edges: h half sizes along x, y and their cross
    x=rig.n_(np.array(x,float));y=np.array(y,float);y=rig.n_(y-x*(x@y));z=np.cross(x,y);V=[];F=[];key={}
    g_=np.linspace(-1,1,n+1)
    def at(p):
        k=tuple(np.round(p,5))
        if k not in key:
            q=np.array(p);l=np.maximum(np.abs(q)-(1-r),0);m=np.linalg.norm(l);q=np.sign(q)*(np.minimum(np.abs(q),1-r)+(l/m*r if m>1e-9 else 0)*(1 if m>r else m/r if m>1e-9 else 0)) if m>r else q
            key[k]=len(V);V.append(np.array(c_)+x*q[0]*h[0]+y*q[1]*h[1]+z*q[2]*h[2])
        return key[k]
    for ax in range(3):
        for s in(-1,1):
            for i in range(n):
                for k in range(n):
                    q=[]
                    for a,b in((i,k),(i+1,k),(i+1,k+1),(i,k+1)):
                        p=[0,0,0];p[ax]=s;p[(ax+1)%3]=g_[a];p[(ax+2)%3]=g_[b];q.append(at(p))
                    F.append(q if s>0 else q[::-1])
    V=np.array(V);U=np.stack([(V-c_)@z+(V-c_)@x,(V-c_)@y],1);return V,F,U-U.min(0),F
def band(C_,width,gap,thick=.004,lift=True):
    C_=C_.copy()
    d,i=TKD.query(C_,6);N=BN[TT[i]].mean(1);N/=np.linalg.norm(N,axis=1,keepdims=True)
    if lift:h=((C_-P0[0][TT[i]].mean(1))*N).sum(1);C_+=N*np.maximum(gap-h,0)[:,None]
    for _ in range(3):C_[1:-1]=.5*C_[1:-1]+.25*(C_[2:]+C_[:-2]);N[1:-1]=.5*N[1:-1]+.25*(N[2:]+N[:-2])
    T_=np.gradient(C_,axis=0);T_/=np.linalg.norm(T_,axis=1,keepdims=True);S_=np.cross(N,T_);S_/=np.linalg.norm(S_,axis=1,keepdims=True)
    R=np.stack([C_-S_*width-N*thick,C_-S_*width,C_+N*.001,C_+S_*width,C_+S_*width-N*thick],1);return grid(R,False)
def all_(gs,zs=None):  # several pieces as one, each with a zone
    j_=join(*gs);z=np.concatenate([np.full(len(g[0]),63. if zs is None else zs[k]) for k,g in enumerate(gs)]);return j_,z
def bound(V,k=8,soft=.02,stiff=None):  # weights of the trunk under it; stiff: one bone for all of it
    w=np.zeros((len(V),len(rig.B)))
    if stiff:w[:,BI[stiff]]=1;return w
    d,i=TKD.query(V,k);q=1/(d+soft)**2;q/=q.sum(1,keepdims=True);return (W[TT[i]]*q[:,:,None]).sum(1)
GS=('fem','heavy','thin','musc')
def gear(n,gs,want,zs=None,stiff=None,deltas=GS):
    j_,z=all_(gs,zs);return hat(n,j_,want,bound(j_[0],stiff=stiff),z,deltas=deltas)
PI_=np.pi
# belts. The second colour is metal
bk=around(1.005,0,.022);gear('belt',[grid(hoop(.990,1.020,.014)),rbox(bk+[.001,0,0],(.003,.019,.024),r=.4)],[700,300,90,30],[63,128],'pelvis')
def at_(a,y,out,h):p=around(y,a,out);return rbox(p,h,(np.cos(a),0,np.sin(a)),(0,1,0),.35)
gear('duty',[grid(hoop(.985,1.028,.020)),rbox(around(1.005,0,.027),(.003,.020,.026),r=.4),at_(PI_/2*.93,.945,.034,(.017,.082,.036)),at_(PI_/2*.95,1.035,.036,(.013,.030,.018)),at_(-PI_/2*.98,.985,.034,(.015,.058,.022)),at_(-.62,1.005,.034,(.012,.027,.025)),at_(.62,1.005,.034,(.012,.027,.025)),at_(-1.0,1.0,.034,(.012,.032,.018)),at_(PI_*.92,1.0,.032,(.014,.030,.032)),at_(-PI_*.75,1.01,.034,(.016,.045,.028))],[2600,900,240,60],[63,128]+[63]*8,'pelvis')
# apron: a bib and a skirt, tied behind
def panel():
    # The apron turns around the waist. Below it the folds run down to a free hem.
    y,across=np.meshgrid(np.linspace(1.235,.610,30),np.linspace(-1,1,25),indexing='ij')
    drop=arms.smooth(1.020,.717,y)
    width=np.interp(y,[.61,.91,1.,1.075,1.170,1.235],[.196,.178,.171,.125,.100,.095])
    z=across*width
    x=np.interp(y,[.61,.91,1.,1.19,1.235],[.171,.174,.172,.170,.165])
    x-=(.022+.037*arms.smooth(1.140,1.014,y)-.045*drop)*across**2
    x+=(.002+.005*drop)*np.sin(83*z+4*y+np.sin(19*z+6*y))
    y+=drop*(.005*np.sin(22*z)+.004*np.sin(63*z))
    return grid(np.stack([x,y,z],2),False,True)
def binding():
    # Carry the waist tape into the side of the panel, with an overlap.
    a=np.linspace(.73,2*np.pi-.73,48)
    x=.021+.133*np.cos(a)+.030*np.maximum(0,np.cos(a))
    z=.188*np.sin(a)
    return grid(np.stack([np.stack([x,x*0+y,z],1) for y in (1.015,1.006,.994)],0),False)
def halter():
    # A continuous loop over the collar, with its two ends sewn under the bib.
    one=np.array([[152,1216,77],[159,1245,77],[143,1298,80],[118,1345,82],[95,1384,86],
                  [76,1420,90],[38,1441,86],[-6,1452,84],[-38,1456,75],[-62,1458,53]])
    path=fine(np.vstack([one,[-74,1458,0],one[::-1]*[1,1,-1]])*.001,54)
    tangent=np.gradient(path,axis=0)
    outward=path*[1,0,1]
    outward[:,1]=np.maximum(0,path[:,1]-1.355)
    cross=np.cross(tangent,outward)
    cross/=np.linalg.norm(cross,axis=1,keepdims=True)
    return grid(path[:,None,:]+cross[:,None,:]*np.array([-.012,0,.012])[None,:,None],False,True)
ap=panel()
j_,z=all_([ap,binding(),halter()],[63,80,80])
w_=bound(j_[0])
y_=j_[0][:,1]
low=y_<1.085
w_[low]=0
w_[low,BI['pelvis']]=1
hat('apron',j_,[1700,600,180,50],w_,z,deltas=GS)
# backpack: a soft box on the shoulder blades, a pocket on it, straps over the shoulders and under the arms
def sack(c_,rows,nc=36,p=3.2):  # rows of (height, half width, depth, how far out)
    a=np.linspace(0,2*PI_,nc,endpoint=False);R=[]
    for y,w,d,o in rows:co,si=np.cos(a),np.sin(a);k=(np.abs(co)**p+np.abs(si)**p)**(-1/p);R.append(np.stack([c_[0]-o-d*co*k,np.full(nc,y),c_[2]+w*si*k],1))
    return grid(fine(np.array(R),18))
bx=around(1.25,PI_,.0)[0];pack=sack((bx,0,0),[(1.02,.02,.015,.055),(1.022,.115,.050,.060),(1.06,.140,.072,.072),(1.16,.146,.080,.080),(1.28,.144,.074,.076),(1.37,.128,.058,.064),(1.415,.085,.035,.046),(1.422,.02,.012,.040)])
pock=sack((bx,0,0),[(1.045,.02,.010,.140),(1.047,.090,.030,.138),(1.09,.112,.042,.142),(1.16,.112,.040,.146),(1.205,.098,.026,.142),(1.210,.02,.008,.136)])
def harness(side):
    # One length of webbing from the top seam down to the bottom corner.
    path=np.array([[-134,1387,72],[-101,1423,85],[-43,1455,96],[13,1455,101],
                   [77,1425,99],[114,1376,98],[140,1318,96],[149,1258,98],
                   [144,1206,108],[127,1166,127],[94,1130,148],[42,1104,162],
                   [-15,1086,157],[-69,1072,141],[-122,1056,109]])
    spine=fine(path*[.001,.001,.001*side],55)
    tangent=np.gradient(spine,axis=0)
    tangent/=np.linalg.norm(tangent,axis=1,keepdims=True)
    outward=spine-[.018,0,0]
    outward[:,1]=np.maximum(spine[:,1]-1.321,0)
    # The pad turns over the shoulder, then lies flat against the ribs.
    outward[:,2]*=.28+.72*arms.smooth(1.227,1.103,spine[:,1])
    edge=np.cross(outward,tangent)
    edge/=np.linalg.norm(edge,axis=1,keepdims=True)
    normal=np.cross(tangent,edge)
    pad=arms.smooth(1.126,1.236,spine[:,1])
    width=(.012+.012*pad)[:,None]*edge
    depth=(.0016+.0037*pad)[:,None]*normal
    rows=[spine+width*a+depth*b for a,b in [(-1,-.76),(-1,.20),(-.88,.8),(0,1),(.88,.8),(1,.2),(1,-.76),(0,-1)]]
    return grid(np.stack(rows,1))
j_,z=all_([pack,pock,harness(1),harness(-1)],[63,63,88,88])
w_=bound(j_[0])
# Keep the bag off the arms even with the hands above the head.
w_[:,6:11]=0
w_[:,12:17]=0
w_/=np.maximum(1e-8,w_.sum(1,keepdims=True))
hat('backpack',j_,[3400,1100,320,80],w_,z,deltas=GS)
# a bag on the left hip, its strap across
def bagbox(y,a,h,out):p=around(y,a,out);return rbox(p,h,(np.cos(a),0,np.sin(a)),(0,1,0),.4,5)
def across():
    path=np.array([[98,985,-211],[119,1045,-174],[144,1116,-107],[158,1211,-31],
                   [157,1290,38],[119,1374,91],[72,1426,111],[11,1454,119],[-46,1449,119],
                   [-102,1390,89],[-126,1306,42],[-129,1214,-34],[-122,1110,-122],
                   [-99,1048,-177],[-79,994,-212]])
    return band(fine(path*.001,52),.016,0,lift=False)
def satchel():
    a=-PI_/2*.96
    items=[bagbox(.93,a,(.045,.095,.125),.052),bagbox(.958,a,(.050,.062,.128),.054),across()]
    g,z=all_(items,[63,63,88])
    w=bound(g[0],stiff='pelvis')
    # Leave the bag on the hip when the wearer turns.
    f=z==88
    h=g[0][f,1]
    v=arms.smooth(1.01,1.315,h)
    w[f,BI['pelvis']]=1-v
    w[f,BI['chest']]=v
    hat('satchel',g,[1800,630,200,60],w,z,deltas=('heavy','thin','fem'))
satchel()
# One blade with a dimple below the knot. Figure fits it to the button placket.
def necktie():
    u,y=np.meshgrid(np.array([-1.,-.94,-.54,0,.54,.94,1.]),np.r_[np.linspace(1.403,1.323,7),np.linspace(1.30,1.020,15),1.004])
    width=np.interp(y,[1.004,1.04,1.30,1.374,1.403],[.031,.033,.023,.016,.013])
    dip=np.exp(-((y-1.38)/.034)**2)
    x=.12+.002*(1-u**2)+dip*(.003-.005*np.cos(u*5))-.0017*(abs(u)>.98)
    blade=grid(np.stack([x,y-.029*(1-abs(u))*arms.smooth(1.029,1.004,y),width*u],-1),False,True)
    a,v=np.meshgrid(np.arange(16)*np.pi/8,np.linspace(0,1,7))
    r=np.interp(v,[0,.16,.84,1],[.31,1,1,.32])
    knot=grid(np.stack([.125+.012*r*np.cos(a),1.429-.039*v-.003*np.cos(a)*v,r*(.024-.010*v)*np.sin(a)],-1),True,True)
    # Bridge the V under the points with the shirt's own colour.
    u,v=np.meshgrid(np.linspace(-1,1,13),np.linspace(0,1,5))
    z=u*(.052-.022*v)
    x=.116-.022*u**2-.006*v**3
    stand=grid(np.stack([x,1.426+.005*u**2-.083*v,z],-1),False,True)
    g,zones=all_([blade,knot,stand],[63,63,128])
    y=g[0][:,1]
    w=np.zeros((len(y),len(rig.B)))
    w[:,BI['pelvis']]=arms.smooth(1.17,.956,y)
    w[:,BI['spine']]=arms.smooth(1.30,1.133,y)*(1-w[:,BI['pelvis']])
    w[:,BI['chest']]=1-w.sum(1)
    hat('tie',g,[540,248,98,36],w,zones,deltas=GS)
necktie()
# badge on the chest, patches on the shoulders
bp=around(1.30,-.55,.010);gear('badge',[rbox(bp,(.003,.022,.017),(np.cos(-.55),.15,np.sin(-.55)),r=.6),rbox(around(1.30,.55,.010),(.0025,.0055,.026),(np.cos(.55),.15,np.sin(.55)),r=.4)],[220,120,40,12])
pv=[];pf=[]
for s in(0,1):
    S_,E_=j[rig.SHR if s else rig.SHL],j[rig.ELR if s else rig.ELL];o=1 if s else -1;q=S_+(E_-S_)*.30;ds,i=cKDTree(P0[0][:13380]).query(q+np.array([.01,0,o*.09]),4);p=P0[0][i].mean(0);nn=BN[i].mean(0);pv.append(rbox(p+nn*.0085,(.0014,.034,.028),nn,-(E_-S_),r=.7,n=4))
j_,z=all_(pv);w=np.zeros((len(j_[0]),len(rig.B)));w[:,BI['uarmL']]=j_[0][:,2]<0;w[:,BI['uarmR']]=j_[0][:,2]>0;hat('patches',j_,[380,160,48,24],w,z,deltas=('fem','heavy','musc'))
# ---- more hats
def still_hat(n,name,want,up=0,grow=1.03):
    q=mh.Clo(mh.R+f'/pack/clothes/{name}/{[x for x in os.listdir(mh.R+"/pack/clothes/"+name) if x.endswith(".mhclo")][0]}');V0,V,M,_=zero(0);X=rig.G(q.fit(V0)*.1);X[:,1]-=V0[:13380,1].min()*.1;X=rig.skin(X,np.eye(len(rig.B))[np.full(len(X),BI['head'])],M);cc=X.mean(0);X=cc+(X-cc)*[grow,1,grow]+[0,up,0];return hat(n,(X,[list(f) for f in q.F],q.VT.copy(),[list(f) for f in q.FT]),want)
still_hat('fedora','fedora01',[1200,700,240,70],.004)
def lid(rim_y,out,crown,brim=None):  # a round crown over the skull; brim: (how far, how much lower) by angle
    B_=dome(16,56,lambda th:rimC(th)*0+rim_y(th),crown);gs=[grid(B_)]
    if brim:
        a=np.linspace(0,2*np.pi,56,endpoint=False);r0=B_[0];d=(r0-HC)*[1,0,1];d/=np.linalg.norm(d,axis=1,keepdims=True);R=[]
        for t in np.linspace(0,1,6):far,dn=brim(a);R.append(r0+d*(far*t)[:,None]-np.array([0,1,0])*(dn*t**1.3)[:,None])
        R=np.array(R);gs+=[grid(R[::-1]),grid(R[::-1]-[0,.002,0])]
    return join(*gs)
hat('bucket',lid(lambda th:np.interp(np.abs(np.where(th>np.pi,th-2*np.pi,th)),[0,1.4,np.pi],[.30,.16,-.02]),0,lambda th,t:.010+.012*np.sin(np.pi*np.clip(t*1.3,0,1))+.004*np.cos(th*0),lambda a:(np.full_like(a,.050),np.full_like(a,.030))),[2400,900,280,80])
ridge=lambda th:np.exp(-(np.sin(th)/.10)**2)
hat('hardhat',lid(lambda th:np.interp(np.abs(np.where(th>np.pi,th-2*np.pi,th)),[0,1.4,np.pi],[.34,.24,.10]),0,lambda th,t:.022+.010*np.sin(np.pi*np.clip(t,0,1))+.004*ridge(th)*np.clip(t*2,0,1),lambda a:(.012+.030*np.exp(-(np.where(a>np.pi,a-2*np.pi,a)/.75)**2),.004+.008*np.exp(-(np.where(a>np.pi,a-2*np.pi,a)/.75)**2))),[2400,900,280,80])
# peaked cap: a band, a wide flat top tilted up in front, a shiny peak (128) and a badge (129)
B_=dome(10,56,rimC,lambda th,t:.0085+0*th);a_=np.linspace(0,2*np.pi,56,endpoint=False);b0=B_[0];d=(b0-HC)*[1,0,1];d/=np.linalg.norm(d,axis=1,keepdims=True);b1=b0+[0,.040,0]+d*.003;tilt=.014*np.cos(a_)[:,None]*[0,1,0]
top_=np.array([b0,b0+[0,.012,0]+d*.003,b0+[0,.026,0]+d*.003,b1,b1+d*.022+[0,.014,0]+tilt*.6,b1+d*.032+[0,.026,0]+tilt,b1+d*.026+[0,.036,0]+tilt,*[b1.mean(0)+(b1+d*.026-b1.mean(0))*k+[0,.036+.006*(1-k),0]+tilt*k for k in(.75,.45,.12)]])
pk2=pk.copy();pk2[:,:,1]-=.018*np.linspace(0,1,7)[:,None];hat('service',*[x for x in [all_([grid(top_),grid(pk2,False),grid(pk2-[0,.002,0],False,True),rbox(b0[0]+[.008,.036,0],(.003,.020,.018),r=.7)],[63,128,128,129])][0][:1]],[2600,900,280,80],zone=all_([grid(top_),grid(pk2,False),grid(pk2-[0,.002,0],False,True),rbox(b0[0]+[.008,.036,0],(.003,.020,.018),r=.7)],[63,128,128,129])[1])
pl=lambda k:.004*np.sign(np.sin(a_*14))*np.abs(np.sin(a_*14))**.5*k
ck=np.array([b0,b0+[0,.05,0]+d*.002,b0+[0,.055,0]+d*.004]+[b0+[0,y,0]+d*(o+pl(1))[:,None] for y,o in((.075,.016),(.10,.030),(.125,.036),(.145,.030))]+[b0.mean(0)+(b0-b0.mean(0))*k+[0,y,0] for k,y in((.9,.158),(.55,.164),(.15,.165))]);hat('cook',grid(ck),[2200,800,260,70])
# a hood drawn up: over the skull, open round the face, into the neck of the coat
hd2=dome(26,60,lambda th:np.interp(np.abs(np.where(th>np.pi,th-2*np.pi,th)),[0,.5,1.0,1.5,np.pi],[.62,.55,.10,-.75,-.80]),lambda th,t:.020+.020*np.sin(np.pi*np.clip(t,0,1))+.012*np.exp(-((np.where(th>np.pi,th-2*np.pi,th))/.9)**2)*(1-t));hat('hoodup',grid(hd2),[2400,900,280,70])

# collars: one that stands, with a gap in front, and one that is turned down
def ringed(prof,gap,n=60,rows=14):
    a=np.linspace(gap,2*np.pi-gap,n);R=[]
    for yf,yb,xf,xb,z_ in prof:co,si=np.cos(a),np.sin(a);R.append(np.stack([.020+np.where(co>0,xf,xb)*co,yb+(yf-yb)*(.5+.5*co),z_*si],1))
    return fine(np.array(R),rows)
CL=('fem','heavy','musc')
# The low band of a cook's coat wraps across the opening.
def chef():
    band=ringed([(1.390,1.429,.087,.078,.086),(1.403,1.446,.088,.078,.084),
                 (1.421,1.464,.085,.077,.081),(1.436,1.479,.082,.076,.078),
                 (1.437,1.480,.080,.074,.076),(1.434,1.477,.079,.073,.075),
                 (1.415,1.457,.080,.074,.077)],-.26,n=49,rows=11)
    # Turn down the outer corner of the overlap.
    band[:,:5,0]+=np.array([.005,.005,.004,.003,.001])
    band[:,:2,1]-=np.array([.009,.003])
    g=grid(band,False)
    hat('chef',g,[960,360,104,36],tubew(g[0]),deltas=CL)
chef()
g=grid(ringed([(1.384,1.427,.093,.085,.094),(1.407,1.456,.096,.085,.091),(1.452,1.494,.084,.080,.082),(1.478,1.516,.080,.079,.080),(1.482,1.520,.076,.076,.076),(1.474,1.512,.072,.073,.072),(1.445,1.478,.072,.072,.072)],.05),False);hat('stand',g,[1500,500,150,40],tubew(g[0]),deltas=CL)
g=grid(ringed([(1.430,1.470,.074,.070,.070),(1.462,1.505,.078,.074,.073),(1.470,1.512,.084,.079,.078),(1.466,1.508,.092,.088,.086),(1.440,1.484,.108,.106,.104),(1.400,1.452,.128,.128,.124),(1.394,1.446,.126,.127,.122)],.34),False);v_=lies(g[0],g[1],.030,1.475);hat('turn',(v_,*g[1:]),[1600,500,150,40],tubew(v_),deltas=CL)

# Drawstrings start on the two tabs and bend over the chest.
def cord(z0,ln):
    t=np.linspace(0,1,21)
    y=1.405-t*ln
    x=np.interp(y,[1.19,1.26,1.30,1.35,1.39,1.405],[.163,.160,.146,.128,.122,.116])
    z=z0*(1+.11*t)+.004*np.sin(t*5+z0*90)
    a=np.linspace(0,2*np.pi,8,endpoint=False)
    C=np.stack([x,y,z],1)
    ring=np.stack([np.cos(a),np.zeros_like(a),np.sin(a)],1)
    rope=grid(C[:,None,:]+ring*.0024,turn=True)
    tip=grid(C[-1]+ring*np.array([.003,.0032,.0032,.001])[:,None,None]-np.array([0,.002,.014,.015])[:,None,None]*[0,1,0],turn=True)
    b=np.linspace(0,2*np.pi,13)
    rim=np.stack([np.zeros_like(b),np.cos(b),np.sin(b)],1)
    eyelet=grid(C[0]+rim[:,None,:]*(.0046+.0014*np.cos(a[:,None]))+np.sin(a[:,None])*[.0014,0,0])
    return rope,tip,eyelet
gear('strings',[*cord(-.035,.153),*cord(.034,.177)],[1120,400,100,24],[63,128,128,63,128,128])
