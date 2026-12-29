# What is worn on the head and round the neck, laid over the plain head of a man: a radius for every direction, and cloth a little outside of it
HC=j[rig.HEAD]+np.array([-.016,.022,0]);hv=Pm[:13380][(HEADW>.6)&(Pm[:13380,1]>1.44)]-HC;hv=hv[np.linalg.norm(hv,axis=1)>.03]
def reach(d,wide=.93):  # how far the skull goes that way: half its hull, half its own radius; ears are pressed flat
    v=hv[~((np.abs(hv[:,2])>.078)&(hv[:,1]<.03))];l=np.linalg.norm(v,axis=1);c_=v@d.T;q=c_/l[:,None];h=np.where(q>wide,c_,0).max(0);w_=np.exp(-(1-q)/.004)+1e-12;return .5*h+.5*(w_*l[:,None]).sum(0)/w_.sum(0)
def dome(rows,cols,low,add,peak=np.pi/2):  # rows from the rim up. low(theta): elevation of the rim, add(theta,t): out of the skull
    th=np.linspace(0,2*np.pi,cols,endpoint=False);P=np.zeros((rows,cols,3))
    for i in range(rows):
        t=i/(rows-1);e=low(th)*(1-t)+peak*.985*t;d=np.stack([np.cos(e)*np.cos(th),np.sin(e),np.cos(e)*np.sin(th)],1);P[i]=HC+d*(reach(d)[:,None]+add(th,t)[:,None])
    for _ in range(8):P[1:-1]=.5*P[1:-1]+.125*(np.roll(P,1,1)+np.roll(P,-1,1))[1:-1]+.125*(P[2:]+P[:-2])
    return P
def grid(P,closed=True,turn=False):  # rows x columns of corners into quads and uv in metres
    R,C_,_=P.shape;F=[];T=[];n=C_ if closed else C_-1;V=P.reshape(-1,3);uv=[];row=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=2).mean(1))];per=np.linalg.norm(np.diff(np.concatenate([P,P[:,:1]],1),axis=1),axis=2).sum(1).max()
    for i in range(R):
        for k in range(C_+1):uv.append([per*k/C_,row[i]])
    for i in range(R-1):
        for k in range(n):
            q=[i*C_+k,i*C_+(k+1)%C_,(i+1)*C_+(k+1)%C_,(i+1)*C_+k];t=[i*(C_+1)+k,i*(C_+1)+k+1,(i+1)*(C_+1)+k+1,(i+1)*(C_+1)+k]
            if not turn:q=q[::-1];t=t[::-1]
            F.append(q);T.append(t)
    return V.copy(),F,np.array(uv),T
def join(*g):
    V=[];F=[];U=[];T=[];a=b=0
    for v,f,u,t in g:V.append(v);U.append(u+[0,sum(x[:,1].max()+.02 for x in U)]);F+=[[i+a for i in q] for q in f];T+=[[i+b for i in q] for q in t];a+=len(v);b+=len(u)
    return np.concatenate(V),F,np.concatenate(U),T
PLAIN=tex('plain',np.dstack([np.full((512,512,2),128/255),np.ones((512,512)),np.zeros((512,512))]),4.)
HS=('fem','wide','tall','african','asian','old','temple')
def hat(n,g,want,wts='head',zone=None,puff=0,deltas=HS,body_=0):
    V,F,U,T=g;U=U-U.min(0);sz=max(U.max(),.05);w=np.zeros((len(V),len(rig.B)))
    if isinstance(wts,str):w[:,BI['head']]=1
    else:w=wts
    only=np.zeros(19158,bool);only[:13380]=(HEADW>.6)&(P0[0][:13380,1]>1.43) if isinstance(wts,str) else True
    dl,_,_=follow(V,0,deltas,14,.03,only);ft,_=weld(F,T);o=opened(V,nor(V,ft),np.concatenate([V[ft],P0[0][weld([a for a,_ in BODYF],[b for _,b in BODYF])[0]]]),64,.05)
    p=part(n,V,F,T,U/sz*.98+.01,w,dl,want,None,.35+.65*o,np.full(len(V),63) if zone is None else zone,tex=PLAIN,kind=4);p['metre']=sz/.98;return p
# ---- a toque: folded brim over the brow and the tops of the ears
def rimT(th):return np.interp(np.abs(np.where(th>np.pi,th-2*np.pi,th)),[0,.6,1.35,2.2,np.pi],[.30,.26,-.06,-.42,-.50])
B1=dome(22,56,rimT,lambda th,t:.0075+.010*np.exp(-((t-1)/.35)**2)-.004*np.cos(th)*t)
def cuff(P,k,out):  # the brim turned up, k rows of it
    r=P[:k].copy();N=r-HC;N/=np.linalg.norm(N,axis=2,keepdims=True);return np.concatenate([(P[0]+N[0]*-.001)[None]-[0,.001,0],(P[0]+N[0]*out*.6)[None]-[0,.004,0],r+N*out,(P[k-1]+N[k-1]*.0015)[None]],0)
g1=grid(B1);g2=grid(cuff(B1,8,.0055));V_=join(g2,g1);z_=np.concatenate([np.full(len(g2[0]),20.),np.full(len(g1[0]),63.)]);hat('toque',V_,[3400,1100,360,90],zone=z_)
# ---- a cap with a peak
def rimC(th):a=np.abs(np.where(th>np.pi,th-2*np.pi,th));return np.interp(a,[0,.7,1.4,2.3,np.pi],[.34,.33,.20,-.02,-.06])
C1=dome(14,48,rimC,lambda th,t:.0085+.007*np.sin(np.pi*np.clip(t*1.2,0,1))*(np.cos(th)*.6+.6))
u=np.linspace(-1,1,17);pk=np.zeros((7,17,3))
for a in range(17):
    th=u[a]*.86;e=rimC(np.array([th]))[0];d=np.array([np.cos(e)*np.cos(th),np.sin(e),np.cos(e)*np.sin(th)]);r0=HC+d*(reach(d[None])[0]+.0085)
    for b in range(7):
        q=b/6;L_=.004+.066*np.sqrt(max(0,1-abs(u[a])**2.4));pk[b,a]=r0+np.array([L_*q,-.012*q-.006*q*q-.55*(L_*q)*0,0])+np.array([0,-.012*(u[a]**2)*q,0])
# The bill can point either way. The crown keeps the shape of the forehead.
def ballcap(back):
    a=np.arange(48)*np.pi/24
    panel=np.cos(6*a)
    radial=C1-HC
    crown=C1+radial*(.046-.020*np.exp(-((1-panel)/.12)**2))[None,:,None]
    crown[-1,:,0:3:2]=HC[0:3:2]+.01*radial[-1,:,0:3:2]
    peak=pk.copy()
    if back:
        for i,angle in enumerate(np.pi+u*.86):
            e=rimC(np.array([angle]))[0]
            d=np.array([np.cos(e)*np.cos(angle),np.sin(e),np.cos(e)*np.sin(angle)])
            foot=HC+d*(reach(d[None])[0]+.0085)
            peak[:,i]=foot+(pk[:,i]-pk[0,i])*[-1.,.58,-1.]
    roll=cuff(crown,3,.0021)
    hat('capback' if back else 'cap',join(grid(crown),grid(roll),grid(peak,False),grid(peak-[0,.0022,0],False,True)),[2350,930,300,86])
ballcap(False)
ballcap(True)
# ---- a turban: turns of cloth one over the other, crossing over the brow
def rimU(th):a=np.abs(np.where(th>np.pi,th-2*np.pi,th));return np.interp(a,[0,.5,1.3,2.2,np.pi],[.36,.28,-.04,-.36,-.42])
def turns(th,t):
    a=np.where(th>np.pi,th-2*np.pi,th);s=t*6.2+.85*np.exp(-(a/.45)**2)*np.sign(a+1e-9)*0+1.5*(1-np.exp(-np.abs(a)/.5));f=s-np.floor(s);ridge=np.sqrt(np.clip(f*(1.25-f)*2.2,0,1));return .007+.025*np.sin(np.pi*np.clip(t*.98,0,1)**.62)**.9+.0065*ridge*np.clip(t*9,0,1)
hat('turban',grid(dome(46,72,rimU,turns)),[5200,1500,420,100])
exec(open(H+'/wraps.py').read())
