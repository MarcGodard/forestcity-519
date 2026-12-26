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
def strap(path,width,gap,thick=.004,n=40):  # a band along points of the trunk: each (height, round it)
    from scipy.interpolate import CubicSpline
    p=np.array(path,float);t=np.linspace(0,1,len(p));q=CubicSpline(t,p,axis=0)(np.linspace(0,1,n))if len(p)>2 else p
    return band(np.array([around(y,a,gap) for y,a in q]),width,gap,thick)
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
def panel(rows,cols):
    R=np.zeros((rows,cols,3))
    for i in range(rows):
        y=1.27-.62*i/(rows-1);half=np.interp(y,[.65,.98,1.10,1.27],[1.05,1.05,.62,.40])
        for k in range(cols):
            a=(k/(cols-1)*2-1)*half;p=around(max(y,.88),a,.020);R[i,k]=p*[1,0,1]+[0,y,0]
    for i in range(1,rows):R[i,:,0]=np.maximum(R[i,:,0],R[i-1,:,0]-.012)
    return R
AP=panel(22,18);w_=bound(AP.reshape(-1,3));lw=np.clip((.93-AP.reshape(-1,3)[:,1])/.2,0,1)[:,None]*.55;zz=np.clip(.5+AP.reshape(-1,3)[:,2]/.2,0,1);v=np.zeros_like(w_);v[:,BI['thighL']]=1-zz;v[:,BI['thighR']]=zz;pw=np.zeros_like(w_);pw[:,BI['pelvis']]=1;yy_=AP.reshape(-1,3)[:,1]
w_=np.where((yy_<.95)[:,None],pw*(1-lw)+v*lw,w_);gs=[grid(AP,False,True),strap([(1.005,1.0),(1.005,1.9),(1.005,PI_)],.011,.014,n=16),strap([(1.005,-1.0),(1.005,-1.9),(1.005,-PI_)],.011,.014,n=16)]
def over(s,z0,z1,y0,back,wide,gap,n=26):  # from the front up over a shoulder and down the back
    f=around(y0,np.arctan2(z0,.12)*s,gap);b=around(back,(PI_-np.arctan2(z1,.10))*s,gap);t=np.linspace(0,1,n)[:,None];top=np.array([-.020,1.452+gap*.5,s*(z0+z1)*.5]);C_=(1-t)**2*f+2*t*(1-t)*(top*2-(f+b)*.5)+t*t*b;return band(C_,wide,gap)
gs+=[over(1,.055,.050,1.262,1.40,.011,.012),over(-1,.055,.050,1.262,1.40,.011,.012)];j_,z=all_(gs);w2=np.concatenate([w_,bound(j_[0][len(w_):])]);hat('apron',j_,[1500,600,180,50],w2,z,deltas=GS)
# backpack: a soft box on the shoulder blades, a pocket on it, straps over the shoulders and under the arms
def sack(c_,rows,nc=36,p=3.2):  # rows of (height, half width, depth, how far out)
    a=np.linspace(0,2*PI_,nc,endpoint=False);R=[]
    for y,w,d,o in rows:co,si=np.cos(a),np.sin(a);k=(np.abs(co)**p+np.abs(si)**p)**(-1/p);R.append(np.stack([c_[0]-o-d*co*k,np.full(nc,y),c_[2]+w*si*k],1))
    return grid(fine(np.array(R),18))
bx=around(1.25,PI_,.0)[0];pack=sack((bx,0,0),[(1.02,.02,.015,.055),(1.022,.115,.050,.060),(1.06,.140,.072,.072),(1.16,.146,.080,.080),(1.28,.144,.074,.076),(1.37,.128,.058,.064),(1.415,.085,.035,.046),(1.422,.02,.012,.040)])
pock=sack((bx,0,0),[(1.045,.02,.010,.140),(1.047,.090,.030,.138),(1.09,.112,.042,.142),(1.16,.112,.040,.146),(1.205,.098,.026,.142),(1.210,.02,.008,.136)])
gear('backpack',[pack,pock]+[over(s,.105,.060,1.20,1.37,.024,.024) for s in(1,-1)]+[strap([(1.20,s*.72),(1.13,s*1.35),(1.08,s*2.1),(1.06,s*2.55)],.011,.018,n=20) for s in(1,-1)],[3400,1100,320,80],[63,63,63,63,63,63],None,('heavy','thin','fem'))
# a bag on the left hip, its strap across
def bagbox(y,a,h,out):p=around(y,a,out);return rbox(p,h,(np.cos(a),0,np.sin(a)),(0,1,0),.4,5)
def across(gap,n=60):
    t=np.linspace(0,1,n);a=np.concatenate([np.linspace(0,1,n)]);P_=[]
    for u_ in t:
        if u_<.5:k=u_/.5;P_.append(around(1.00+.43*k,-1.45+2.0*k**.9,gap))
        else:k=(u_-.5)/.5;P_.append(around(1.43-.43*k,PI_-.95+(1.45+.95)*k*0+(PI_-(PI_-.95)+ (PI_-1.65))*k,gap))
    C_=np.array(P_);C_[int(n*.42):int(n*.58)]=np.linspace(C_[int(n*.42)],C_[int(n*.58)-1],int(n*.58)-int(n*.42))+np.sin(np.linspace(0,PI_,int(n*.58)-int(n*.42)))[:,None]*np.array([0,.035,.0]);return band(C_,.013,gap)
gear('satchel',[bagbox(.93,-PI_/2*.96,(.045,.095,.125),.052),bagbox(.958,-PI_/2*.96,(.050,.062,.128),.054),across(.020)],[1500,600,200,60],None,'pelvis',('heavy','thin','fem'))
# tie, as the suit has it
q,ix,F,T=c.piece('male_elegantsuit01',7262);V0,V,o,M,B=c.body(0);X=rig.G(q.fit(V0)*.1)[ix];X[:,1]-=o;Y=rig.skin(X,c.bind(X,V),M);from comp import comps
u_=comps(len(q.VT),T);s2=suit2(np.array([[*Y[f].mean(0),u_[t[0]]] for f,t in zip(F,T)]));fs=[(f,t) for f,t,k in zip(F,T,s2) if k==2];ids=sorted({v for f,_ in fs for v in f});m_={v:i for i,v in enumerate(ids)};tv=Y[ids].copy();tf=[[m_[v] for v in f] for f,_ in fs];tu=sorted({v for _,t in fs for v in t});mu={v:i for i,v in enumerate(tu)}
low=tv[:,1].min();bot=[i for i in range(len(tv)) if tv[i,1]<low+.02]
tail2=np.array([[around(y,0,.012)[0],y,z_*(.030 if y>1.03 else .030*max(0,(y-.985)/.045))] for y in np.linspace(min(1.24,low+.03),.985,14) for z_ in(-1,-.33,.33,1)]).reshape(14,4,3)
gear('tie',[(tv+[.004,0,0],tf,q.VT[tu],[[mu[v] for v in t] for _,t in fs]),grid(tail2,False,True)],[700,300,90,30])
# badge on the chest, patches on the shoulders
bp=around(1.30,-.55,.010);gear('badge',[rbox(bp,(.003,.022,.017),(np.cos(-.55),.15,np.sin(-.55)),r=.6),rbox(around(1.30,.55,.010),(.0025,.0055,.026),(np.cos(.55),.15,np.sin(.55)),r=.4)],[220,120,40,12])
pv=[];pf=[]
for s in(0,1):
    S_,E_=j[rig.SHR if s else rig.SHL],j[rig.ELR if s else rig.ELL];o=1 if s else -1;q=S_+(E_-S_)*.30;ds,i=cKDTree(P0[0][:13380]).query(q+np.array([.01,0,o*.09]),4);p=P0[0][i].mean(0);nn=BN[i].mean(0);pv.append(rbox(p+nn*.0085,(.0014,.034,.028),nn,-(E_-S_),r=.7,n=4))
j_,z=all_(pv);w=np.zeros((len(j_[0]),len(rig.B)));w[:,BI['uarmL']]=j_[0][:,2]<0;w[:,BI['uarmR']]=j_[0][:,2]>0;hat('patches',j_,[380,160,48,24],w,z,deltas=('fem','heavy','musc'))
# high visibility: the trunk of a tee, moved out
g=pickle.load(open(mh.R+'/sim/m_tee.g','rb'));f_=mh.R+'/sim/m_tee.npy';Y2=np.load(f_) if os.path.exists(f_) else g['Y2'];Y2=Y2 if g.get('settled') else rig.settle(Y2);n1=len(g['Y1']);Y=Y2[:n1].copy()
arm_=lambda p:np.abs(p[:,2])>np.interp(p[:,1],[1.10,1.20,1.30,1.38,1.45],[.30,.172,.150,.140,.128])
bad=arm_(Y)|((Y[:,1]>1.445-1.1*np.maximum(0,.115-np.abs(Y[:,2]))*(Y[:,0]>0)));N1=nor(Y,weld(g['F1'],g['T1'])[0]);kf=[k for k,f in enumerate(g['F1']) if not bad[f].any()];Yv=Y+N1*.016
for _ in range(6):
    for l in c.loops([g['F1'][k] for k in kf]):l=np.array(l);Yv[l]=.5*Yv[l]+.25*(np.roll(Yv[l],1,0)+np.roll(Yv[l],-1,0))
Fv=[g['F1'][k] for k in kf];Tv=[g['T1'][k] for k in kf];UVv=g['UV1'].copy();ut=np.unique(np.array(Tv));lo=UVv[ut].min(0);sz=(UVv[ut].max(0)-lo).max();UVv=(UVv-lo)/sz*.98+.01;ft,tt=weld(Fv,Tv);im,hit=raster(512,UVv,tt,Y[ft])
yy=im[...,1];zz=np.abs(im[...,2]);stripe=np.maximum((np.abs(yy-1.045)<.024),(np.abs(zz-.098)<.022)&(yy>1.069))*1.;zip_=(zz<.004)&(im[...,0]>0);m4=np.where(stripe>0,1.,0);m4=np.where(zip_&(stripe<1),.25,m4)
aom,h2=raster(512,UVv,tt,opened(Yv,nor(Yv,ft),Yv[ft],48,.05)[ft][...,None]);im=np.dstack([np.full((512,512,2),128/255),np.where(h2,aom[...,0],1),m4]);im,_=fill(im,hit,6);ti=tex('vest',im,2.);dl,_,_=follow(Yv,0,GS,14,.02);zv=np.full(len(Yv),63.);p=part('vest',Yv,Fv,Tv,UVv,g['w1'],dl,[3000,1000,300,80],None,None,zv,tex=ti,kind=4);p['metre']=1.2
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
g=grid(ringed([(1.425,1.448,.094,.086,.092),(1.440,1.470,.088,.082,.086),(1.462,1.500,.082,.080,.082),(1.478,1.516,.080,.079,.080),(1.482,1.520,.076,.076,.076),(1.474,1.512,.072,.073,.072),(1.445,1.478,.072,.072,.072)],.05),False);hat('stand',g,[1500,500,150,40],tubew(g[0]),deltas=CL)
g=grid(ringed([(1.430,1.470,.074,.070,.070),(1.462,1.505,.078,.074,.073),(1.470,1.512,.084,.079,.078),(1.466,1.508,.092,.088,.086),(1.440,1.484,.108,.106,.104),(1.400,1.452,.128,.128,.124),(1.394,1.446,.126,.127,.122)],.34),False);v_=lies(g[0],g[1],.030,1.475);hat('turn',(v_,*g[1:]),[1600,500,150,40],tubew(v_),deltas=CL)

# the two strings of a hood, with a tip each
def cord(z0,ln):
    t=np.linspace(0,1,10);C_=np.array([[0,1.418-ln*u_,z0*(1+.10*u_)+.004*np.sin(u_*5+z0*90)] for u_ in t]);C_[:,0]=[around(max(1.2,y_),np.arctan2(z_,.12),.024)[0] for y_,z_ in C_[:,1:]];a=np.linspace(0,2*np.pi,6,endpoint=False);return grid(np.array([[p+.0030*np.array([np.cos(v_),0,np.sin(v_)]) for v_ in a] for p in C_]))
gear('strings',[cord(-.038,.150),cord(.036,.168)],[200,120,60,20])
