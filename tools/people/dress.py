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
        h-=dep*.64*e;k=np.maximum(k,.25*e)
    def button(yy,zz,r=.0052,on=1):
        nonlocal h,k
        d=np.hypot(y-yy,z-zz)
        q=arms.smooth(r+.002,r-.002,d)*fr*on
        h+=q*(.0016+.0011*arms.smooth(r,.0,d))-.0010*np.exp(-((d-r-.0008)/.0016)**2)*fr*on
        k=np.where(q>0,.56*q,k)
    def patch(y0,y1,z0,z1,dep=.0016,on=None):
        nonlocal h;on=fr if on is None else on;d=np.maximum(np.maximum(y0-y,y-y1),np.maximum(z0-az,az-z1));e=np.clip(.5-d/.0016,0,1)*on;h+=dep*e;seam(d+.003,.0008,.0005,on)
    if 'shirt' in n or 'open' in n:
        e=np.clip(.5-(az-.015)/.0012,0,1)*fr*(y<1.44);h+=.0012*e;seam(az-.0125,.0007,.0004,fr*(y<1.44))
        for i in range(8):button(1.395-.082*i,.001)
        if n[0]=='m':
            # A flat patch with a doubled lip above and turned corners below.
            edge=np.maximum(1.199-y+np.maximum(0,np.maximum(az-.113,.047-az))*.62,y-1.309)
            edge=np.maximum(edge,np.maximum(z+.034,-z-.126))
            h+=.00086*arms.smooth(.0018,-.0018,edge)*fr
            seam(edge+.003,.001,.00042,fr)
            seam(y-1.297,.0016,.00072,fr*(z<-.034)*(z>-.126))
    if 'scrub' in n:
        # Two low patch pockets with a turned lip, and a pen slot on the chest.
        patch(.918,1.060,.024,.134,.0026)
        seam(y-1.047,.0024,.0020,fr*(az>.024)*(az<.134))
        patch(1.161,1.262,.032,.122,.0019,fr*(z<0))
        seam(az-.100,.0016,.0012,fr*(z<0)*(y>1.161)*(y<1.262))
        seam(y-1.247,.002,.0014,fr*(z<-.032)*(z>-.122))
    if 'hoodie' in n:  # the pouch in front, open at its slanted sides
        hw=np.interp(y,[.930,1.010,1.095],[.150,.150,.095]);d=np.maximum(np.maximum(.930-y,y-1.095),az-hw);h+=.0050*np.clip(.5-d/.003,0,1)*fr;seam(d+.004,.0021,.0010,fr);slit=(y>1.010)*(y<1.095)*fr;k=np.where((np.abs(az-hw)<.0045)*slit>0,.36,k);h-=.004*np.exp(-((az-hw)/.004)**2)*slit
    if any(q in n for q in('tee','shirt','sweater','hoodie','open')):  # soft folds: drawn from under the arms across, and gathered at the waist
        # Short diagonal pulls stop at the side of the chest.
        no=np.sin(z*23+y*9)+.6*np.sin(z*41-y*17+1.3)
        am=.0028 if 'tee' in n else .0035
        side=np.exp(-((az-.146)/.044)**2-((y-1.225)/.078)**2)
        h+=am*.66*side*np.sin((y-.67*az)*114+no*1.7)
        waist=np.exp(-((y-1.006)/.087)**2)*arms.smooth(.024,.11,az)
        h+=am*waist*np.sin((y-.55*(az-.1))*88+no*1.3)
        h+=am*.57*np.exp(-((y-1.07)/.151)**2)*np.sin((z+.16*y)*82+no*1.8)*arms.smooth(.008,.055,az)
    if 'jean' in n or 'trous' in n:
        # Compression across the lap, behind the knee and at the break over the shoe.
        # Each crease dies away before it can form a ring around the leg.
        turn=az-.102
        side=np.sign(z)
        lap=arms.smooth(.032,.094,x)*np.exp(-((az-.078)/.071)**2)
        knee=arms.smooth(.058,-.025,x)*np.exp(-(turn/.073)**2)
        ankle=np.exp(-((y-.165)/.061)**2)
        for at,slope,width,amplitude,place in (
                (.823,.39,.013,.0022,lap),(.863,-.12,.009,-.0014,lap),
                (.478,.29,.016,.0031,knee),(.451,-.32,.010,-.0021,knee),
                (.139,-.51,.011,-.0023,ankle*arms.smooth(.042,-.026,turn)),
                (.174,.37,.014,.0036,ankle*arms.smooth(-.04,.025,x)),
                (.201,-.32,.010,-.0017,ankle*arms.smooth(-.03,.027,turn))):
            d=y-at+slope*turn+.009*np.sin(34*x+17*z+at*32)+.008*side
            h+=amplitude*place*np.exp(-(d/width)**2)
        seam(z,.0010,.0010,(y>.86))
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
        for i in range(4):
            for side in (-1,1):button(1.295-.103*i,side*(.061-.005*i),.0085)
        seam(y-1.0-(az-.10)*.18,.0012,.0024,fr*(az>.05)*(az<.15))
    return h,k
def collar(g,Y):
    # Both shirt cuts share a strip of 20 by 4 quads, folded back down over the stand.
    from scipy.interpolate import CubicSpline
    from collections import defaultdict,deque
    patch=[f for f in g['F0'] if min(f)<20]
    adj=defaultdict(set)
    for f in patch:
        for a,b in zip(f,f[1:]+f[:1]):
            adj[a].add(b)
            adj[b].add(a)
    def distance(i):
        steps={i:0}
        queue=deque([i])
        while queue:
            a=queue.popleft()
            for b in adj[a]:
                if b not in steps:
                    steps[b]=steps[a]+1
                    queue.append(b)
        return np.array([steps.get(k,0) for k in range(len(g['Y0']))])
    fem=g['fem']
    tip=1215-120*fem
    l,r=distance(tip),distance(tip+1)
    assert l[tip+1]==20
    chart=np.stack([.5*(l-r),.5*(l+r)-10,np.isin(np.arange(len(l)),list(adj))],1)
    for key in ('F0','F1'):
        chart=c.catmull(len(chart),g[key],False)[0]@chart
    inside=chart[:,2]>.999
    # The band is sewn on, but the points and the outer edge keep their shape.
    s,t=chart[inside,:2].T
    a=np.abs(s)/2
    top=np.array([[-31,1483,0],[-23,1485,49],[8,1481,77],[46,1467,77],[76,1449,63],[98,1427,35]])
    hem=np.array([[-51,1451,0],[-36,1460,76],[4,1460,112],[50,1444,115],[88,1417,105],[119,1379,77]])
    p=CubicSpline(np.arange(6),top,bc_type=((1,[0,0,53]),'natural'))(a)
    q=CubicSpline(np.arange(6),hem,bc_type=((1,[0,0,86]),'natural'))(a)
    u=np.clip((3-t)/3,0,1)[:,None]
    cut=p+(q-p)*u
    cut+=4*u*(1-u)*np.stack([3*np.cos((5-a)*.63),2+2*np.cos(a),4*np.sin((5-a)*.63)],1)
    if fem:
        cut[:,0]+=np.interp(a,[0,3,5],[10,4,1])
        cut[:,2]*=.95
    cut[:,2]*=np.sign(s)
    k=arms.smooth(4,3,t)[:,None]
    Y[inside]+=k*(.001*cut-Y[inside])
    return chart[:len(g['Y1']),2]

def hang(Y,fem):
    # Span the hollow below the chest with a curve from the shoulder to the waist.
    x,y,z=Y.T
    side=abs(z)
    front=arms.smooth(.047,.101,x)*arms.smooth(.153,.109,side)
    band=arms.smooth(1.015,1.165,y)*arms.smooth(1.375,1.26,y)
    from scipy.interpolate import PchipInterpolator
    depth=PchipInterpolator([1.03,1.15,1.23,1.27,1.32,1.375],
                    [.147,.156,.162,.161,.146,.107] if fem else [.147,.149,.149,.145,.126,.095])(y)
    line=depth-(1.05 if fem else .83)*side**2
    # Keep the button placket and the overlapping pieces in their order.
    amount=front*band*(.80 if fem else .82)
    p=Y.copy()
    if fem:
        # Let the cloth bridge the darts instead of shrinking round each one.
        front=arms.smooth(.050,.107,x)*arms.smooth(.147,.105,side)
        amount=front*arms.smooth(.965,1.128,y)*arms.smooth(1.361,1.285,y)
        line-=.006*arms.smooth(.067,.130,side)
        p[:,0]+=amount*(line-x)*.962
    else:
        p[:,0]+=amount*np.clip(line-x,-.006,.036)
    return p

def shirttail(Y,g):
    # The waist can get trapped between the waistband and a descending arm in the drape.
    # Let the bottom few inches fall clear and keep the folded edge on one curve.
    w=g['w1']
    arm=c.catmull(len(w),g['F1'])[0]@(w[:,6:11].sum(1)+w[:,12:17].sum(1))
    roll=arms.smooth(1.125,.993,Y[:,1])*arms.smooth(.21,.05,arm)
    p=Y.copy()
    for loop in c.loops(g['F2']):
        edge=Y[loop]
        if len(loop)<10 or edge[:,1].mean()>1.04 or abs(edge[:,2].mean())>.08:continue
        # The fronts of a blouse need a little room at the placket.
        lower=edge[:,1]<1.042
        if not lower.any():continue
        edge=edge[lower]
        dist,closest=cKDTree(edge).query(Y)
        target=.933+.014*(edge[:,2]/.18)**2-.004*np.sin(26*edge[:,2])
        if g['name']=='f_shirt':target+=.012
        p[:,1]+=roll*(target-edge[:,1])[closest]*arms.smooth(.138,.0,dist)
    # Soften the change in height around a tucked fold.
    f=np.array(g['F2'])
    e=np.stack([f.ravel(),np.roll(f,1,axis=1).ravel()],1)
    i,j=np.concatenate([e,e[:,::-1]]).T
    degree=np.maximum(1,np.bincount(i,minlength=len(p)))
    rim=np.zeros(len(p),bool)
    for loop in c.loops(g['F2']):rim[loop]=True
    keep=roll*.6
    keep[rim]=0
    for _ in range(15):
        p[:,1]+=keep*(np.bincount(i,weights=p[j,1],minlength=len(p))/degree-p[:,1])
    x,y,z=p.T
    cx=np.interp(y,[.93,1.,1.11],[.007,.012,.037])
    rx=np.interp(y,[.93,1.,1.11],[.138,.135,.107])
    rz=np.interp(y,[.93,1.,1.11],[.197,.185,.149])
    radius=(abs((x-cx)/rx)**2.35+abs(z/rz)**2.35)**(1/2.35)
    scale=roll*(.50+.43*arms.smooth(.052,.132,abs(z)))*(1/np.maximum(.5,radius)-1)
    p[:,0]+=(x-cx)*scale
    p[:,2]+=z*scale
    return p

def scrubs(Y,fem):
    # Draw the front of the neck down to a V and leave room over the hips.
    x,y,z=Y.T
    fall=arms.smooth(1.264,1.409,y)*arms.smooth(.032,.084,x)*np.clip(1-abs(z)/.065,0,1)
    low=arms.smooth(1.19,.93,y)
    p=Y.copy()
    p[:,1]-=.081*fall+(.074 if fem else .050)*low
    p[:,0]+=(.052 if fem else .040)*fall+low*x*.071
    p[:,2]*=1+(.135 if fem else .064)*low
    return p

def press(Y,n,g):
    # Relax the deep lengthwise furrows while preserving the cut at the seat.
    from scipy.interpolate import PchipInterpolator
    y=Y[:,1]
    slim=n=='f_jeans'
    loose=n=='m_trousers'
    shape=np.array([[.100,-.006,.059,.054],[.245,.001,.063,.055],
                    [.375,.013,.071,.061],[.493,.034,.073,.064],
                    [.595,.040,.079,.070],[.708,.039,.090,.083],[.825,.021,.099,.092]])
    if slim:
        shape[:,1]+=[-.004,-.009,-.009,0,.002,.002,0]
        shape[:,2:]-=np.array([.006,.006,.005,.003,0,0,0])[:,None]
    if loose:shape[:,2:]+=[.012,.006]
    x0,rx,rz=PchipInterpolator(shape[:,0],shape[:,1:])(np.clip(y,.1,.825)).T
    # At the inseam the drape can cross the midline. Follow the cut of each leg.
    w=g['w1']
    diff=w[:,21:25].sum(1)-w[:,17:21].sum(1)
    side=c.catmull(len(w),g['F1'])[0]@diff
    side=np.where(abs(side)>.04,np.sign(side),np.sign(Y[:,2]))
    x,z=Y[:,0]-x0,Y[:,2]*side-.102
    r=np.maximum(.33,np.hypot(x/rx,z/rz))
    break_=np.exp(-((y-.167)/.069)**2)
    fold=.0033*break_*np.sin(85*y+43*z+1.6*np.sin(34*x+side))
    fold+=.0028*arms.smooth(.057,-.03,Y[:,0])*np.exp(-((y-.476)/.044)**2)*np.sin(83*y-32*z+8*x)
    inside=arms.smooth(.058,.009,abs(Y[:,2]))
    ease=arms.smooth(.847,.672,y)*(.95 if loose else .91)
    ease+=inside*(1-ease)*arms.smooth(.821,.739,y)
    fold*=arms.smooth(.108,.152,y)
    scale=((1+fold/rx)/r-1)*ease
    p=Y.copy()
    p[:,0]+=scale*x
    p[:,2]+=scale*z*side
    return p

def sleeves(Y,g):
    # Follow the axis of the arm through a soft tube. Keep some bunching above the cuff.
    p=Y.copy()
    pose=rig.stand(g['fem'])
    for j in (rig.SHL,rig.SHR):
        S,E,H=pose[j:j+3]
        axis=rig.n_(H-S)
        u=(Y-S)@axis
        centre=S+np.outer(u,axis)
        centre+=np.outer(np.clip(1-abs(u-.263)/.259,0,1),E-S-axis*((E-S)@axis))
        ray=Y-centre
        radius=np.linalg.norm(ray,axis=1)
        k=arms.smooth(.158,.244,u)*arms.smooth(.114,.084,radius)
        depth=np.interp(u,[.18,.29,.38,.44,.47,.51],[.061,.057,.052,.050,.048,.037])
        depth+=.0023*np.sin(91*u+28*Y[:,0])*arms.smooth(.32,.43,u)
        p+=ray*(k*.78*(depth/np.maximum(.018,radius)-1))[:,None]
    return p

def trouserhem(Y,F,w,dl):
    # Press the edge round the ankle. A slight slope clears the laces.
    for loop in c.loops(F):
        ring=Y[loop].copy()
        if len(loop)<8 or ring[:,1].mean()>.24:continue
        sign=np.sign(ring[:,2].mean())
        foot='R' if sign>0 else 'L'
        centre=np.array([-.006,0,.102*sign])
        for _ in range(3):
            ring=.56*ring+.22*(np.roll(ring,1,0)+np.roll(ring,-1,0))
        ray=(ring-centre)*[1,0,1]
        radius=np.linalg.norm(ray,axis=1,keepdims=True)
        ring=centre+ray*(.33+.67*np.mean(radius)/np.maximum(.001,radius))
        ring[:,1]=.097+.158*ring[:,0]
        # Ease the next few rows into the new line without flattening the break.
        distance,i=cKDTree(Y[loop]).query(Y)
        lift=arms.smooth(.105,0,distance)*(Y[:,2]*sign>0)
        Y+=lift[:,None]*(ring-Y[loop])[i]
        w*=1-lift[:,None]
        w[:,BI['shin'+foot]]+=lift
        # Keep the bottom fold on one plane after fitting the trousers.
        hem=arms.smooth(.046,.0,distance)*(Y[:,2]*sign>0)
        Y[:,1]=np.maximum(Y[:,1],.097+.158*Y[:,0])
        for delta in dl.values():
            delta[:,1]*=1-hem

def crewneck(Y,F,T,UV,w,dl,ao,zone):
    # Bind the neck edge, then turn the last few millimetres under against the skin.
    loop=max(c.loops(F),key=lambda l:Y[l,1].mean())
    F,T=list(F),list(T)
    ring=Y[loop].copy()
    for _ in range(2):
        ring=.62*ring+.19*(np.roll(ring,1,0)+np.roll(ring,-1,0))
    ray=(ring-[.029,0,0])*[1,0,1]
    ray/=np.maximum(.001,np.linalg.norm(ray,axis=1,keepdims=True))
    Y[loop]=ring+.004*ray
    uv={i:u for f,t in zip(F,T) for i,u in zip(f,t)}
    last=loop
    tex=[uv[i] for i in loop]
    # Give the facing a strip of its own so its texture tangents stay defined.
    strip=UV[tex]
    tangent=np.roll(strip,-1,0)-np.roll(strip,1,0)
    inward=tangent[:,::-1]*[-1,1]
    inward/=np.maximum(.0001,np.linalg.norm(inward,axis=1,keepdims=True))
    ao[loop]=.91
    for out,lift,shade in ((.005,.004,.93),(.001,.008,.98),(-.003,.008,.90),(-.014,-.005,.45)):
        start=len(Y)
        Y=np.vstack([Y,ring+out*ray+[0,lift,0]])
        w=np.vstack([w,w[loop]])
        dl={n:np.vstack([d,d[loop]]) for n,d in dl.items()}
        ao=np.r_[ao,np.full(len(loop),shade)]
        zone=np.r_[zone,zone[loop]]
        edge=list(range(start,len(Y)))
        newtex=list(range(len(UV),len(UV)+len(loop)))
        strip=strip+.001*inward
        UV=np.vstack([UV,strip])
        for i in range(len(loop)):
            F.append([last[i-1],last[i],edge[i],edge[i-1]])
            T.append([tex[i-1],tex[i],newtex[i],newtex[i-1]])
        last,tex=edge,newtex
    return Y,F,T,UV,w,dl,ao,zone

def turnback(Y,F,T,w,dl,ao,zone,fem):
    # Turn the hem in towards the wrist. A bent hand can expose the inside of a sleeve.
    pose=rig.stand(fem)
    F,T=list(F),list(T)
    for loop in c.loops(F):
        if len(loop)<10 or abs(Y[loop,2].mean())<.18:continue
        a=rig.SHR if Y[loop,2].mean()>0 else rig.SHL
        E,H=pose[a+1:a+3]
        axis=rig.n_(H-E)
        d=(Y-H)@axis
        r=Y-H-np.outer(d,axis)
        k=arms.smooth(.095,.005,cKDTree(Y[loop]).query(Y)[0])
        radius=.035 if fem else .038
        edge=float(np.clip(d[loop].mean(),-.012,.001))
        ring=H+np.outer(d+(edge-d[loop].mean())*k,axis)
        r/=np.maximum(.001,np.linalg.norm(r,axis=1))[:,None]
        Y+=(ring+r*(radius+.010*(1-k))[:,None]-Y)*k[:,None]
        Y[loop]=H+edge*axis+radius*r[loop]
        inner=H+(edge-.012)*axis+.015*r[loop]
        start=len(Y)
        Y=np.vstack([Y,inner])
        w=np.vstack([w,w[loop]])
        ao=np.r_[ao,np.full(len(loop),.08)]
        zone=np.r_[zone,zone[loop]]
        dl={n:np.vstack([delta,delta[loop]*.55]) for n,delta in dl.items()}
        uv={i:u for f,t in zip(F,T) for i,u in zip(f,t)}
        for i,b in enumerate(loop):
            a=loop[i-1]
            F.append([a,b,start+i,start+(i-1)%len(loop)])
            T.append([uv[a],uv[b],uv[b],uv[a]])
    return Y,F,T,w,dl,ao,zone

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
    src=n.replace('puffer','parka').replace('hoodie','sweater').replace('scrub','tee');g=pickle.load(open(mh.R+f'/sim/{src}.g','rb'));f=mh.R+f'/sim/{src}.npy';Y2=np.load(f) if os.path.exists(f) else g['Y2'];Y2=Y2 if g.get('settled') else rig.settle(Y2);fem=g['fem'];n1=len(g['Y1']);F2,T2=weld(g['F2'],g['T2']);
    top=n[2:] in ('tee','shirt','sweater','open','hoodie','scrub')
    pants='jean' in n or 'trous' in n
    if n in ("f_tee","f_shirt"):Y2=shirttail(Y2,g)
    if top:Y2=hang(Y2,fem)
    elif not pants and 'skirt' not in n:Y2=evened(Y2,F2,fem)
    if 'scrub' in n:Y2=scrubs(Y2,fem)
    leaf=collar(g,Y2) if n[2:] in ('shirt','open') else None
    if pants:Y2=press(ironed(Y2,F2,16),n,g)
    if src.endswith('_sweater'):Y2=sleeves(Y2,g)
    if 'parka' in n or 'coat' in n:Y2=ironed(Y2,F2,16 if 'parka' in n else 6)   # stiff cloth: long folds, no crumple
    if 'puffer' in n:
        Y2=ironed(Y2,F2);Y2=Y2+nor(Y2,F2)*.009*np.clip((1.47-Y2[:,1])/.03,0,1)[:,None]
    Y=Y2[:n1].copy();F1,T1=weld(g['F1'],g['T1'])
    # the level that is drawn takes the mean of what is round each corner
    nb=c.catmull.__name__ and None;N2=nor(Y2,F2);w=g['w1'].copy();low=Y[:,1];wide=n[2:] in('scrub','skirt','coat','parka','puffer','tee','shirt','sweater','open','hoodie')
    if leaf is not None:
        # Keep the collar off the jaw as the wearer looks over a shoulder.
        neck=.65*arms.smooth(1.413,1.490,Y[:,1])
        w*=1-leaf[:,None]
        w[:,BI['neck']]+=neck*leaf
        w[:,BI['chest']]+=(1-neck)*leaf
    if pants:
        # Ease both legs into the same saddle, so the seat cannot swing out between them.
        rise=arms.smooth(.653,.799,low)*arms.smooth(.901,.840,low)*arms.smooth(.075,.016,abs(Y[:,2]))
        w*=1-.68*rise[:,None]
        w[:,BI['pelvis']]+=.68*rise
    if wide:
        a=np.clip((.955-low)/.10,0,1);a=a*a*(3-2*a);zz=np.clip(.5+Y[:,2]/.17,0,1);zz=zz*zz*(3-2*zz);v=np.zeros_like(w);v[:,BI['thighL']]=(1-zz);v[:,BI['thighR']]=zz
        kn=np.clip((.60-low)/.15,0,1)[:,None];hand=(w[:,[BI[q+s] for q in('uarm','uarm2','farm','farm2','hand') for s in 'LR']].sum(1)>.3);a=np.where(hand,0,a)*(.85 if 'skirt' in n or 'coat' in n else .6);w=w*(1-a[:,None])+v*a[:,None]
    sleeved = n[2:] not in ('jeans','trousers','skirt')
    tailoring = np.zeros((n1,2))
    if sleeved:
        w, attachment, pit = arms.sleeve(Y,F1,w)
        borders = c.loops(g['F1'])
        arms.ease(Y,F1,pit,borders)
        if 'tee' in src: arms.cuff(Y,F1,borders,fem)
        tailoring = np.stack([attachment,pit],1)
    if 'puffer' in n:b_,_=rolls(Y);Y=Y+N2[:n1]*(.0045*(b_**2-.5)*np.clip((1.45-Y[:,1])/.05,0,1))[:,None]   # the rest of the roll is in the map
    o2=opened(Y2,N2,Y2[F2],72,.10)   # not the body: it is not there
    if sleeved:
        o2[:n1] += (.82-o2[:n1])*.72*pit
    UV=np.concatenate([g['UV2']]);uy=np.abs(np.corrcoef(np.c_[UV[T2].mean(1),Y2[F2].mean(1)[:,1]][np.abs(Y2[F2].mean(1)[:,2])<.14].T))
    if uy[0,2]>uy[1,2]:UV=UV[:,::-1].copy();g['UV1']=g['UV1'][:,::-1].copy()
    lo=UV[np.unique(T2)].min(0);sz=(UV[np.unique(T2)].max(0)-lo).max();UV=(UV-lo)/sz*.984+.008;UV1=(g['UV1']-lo)/sz*.984+.008
    ar=np.linalg.norm(np.cross(Y2[F2[:,1]]-Y2[F2[:,0]],Y2[F2[:,2]]-Y2[F2[:,0]]),axis=1).sum();q=UV[T2];au=np.abs((q[:,1,0]-q[:,0,0])*(q[:,2,1]-q[:,0,1])-(q[:,1,1]-q[:,0,1])*(q[:,2,0]-q[:,0,0])).sum();metre=(ar/au)**.5
    S=512;hi,hit=raster(S,UV,T2,np.c_[N2,o2,Y2 if 'puffer' in n or 'parka' in n or pants or (top and fem) or 'scrub' in n else g['Y2'],hems(Y2,g['F2'])[1],hems(Y2,g['F2'])[0]][F2])
    N1=nor(Y,F1)
    # tangents of the drawn mesh, as the shader finds them
    q=UV1[T1];e1=Y[F1[:,1]]-Y[F1[:,0]];e2=Y[F1[:,2]]-Y[F1[:,0]];du=q[:,1]-q[:,0];dv=q[:,2]-q[:,0];de=du[:,0]*dv[:,1]-du[:,1]*dv[:,0];de=np.where(np.abs(de)<1e-12,1e-12,de);t=(e1*dv[:,1:]-e2*du[:,1:])/de[:,None];b=(e2*du[:,:1]-e1*dv[:,:1])/de[:,None]
    vals=np.concatenate([N1[F1],np.repeat(t[:,None],3,1),np.repeat(b[:,None],3,1),tailoring[F1]],2);lo_,h1=raster(S,UV1,T1,vals);un=lambda v:v/(np.linalg.norm(v,axis=-1,keepdims=True)+1e-9)
    n_=un(lo_[...,:3]);tt=lo_[...,3:6];tt=un(tt-n_*(tt*n_).sum(-1,keepdims=True));bb=lo_[...,6:9];bb=un(bb-n_*(bb*n_).sum(-1,keepdims=True));nh=un(hi[...,:3])
    r=np.stack([(nh*tt).sum(-1),(nh*bb).sum(-1)],-1);r[~(hit&h1)]=0;r=r*1.35
    h,k=trims(n,hi[...,4:7]);hd,hk=hi[...,7]*1000,hi[...,8];at=17 if 'jean' in n else 21;hm=np.exp(-((hd-at)/1.65)**2)*('skirt' not in n);k=np.maximum(k,.25*hm);h-=.00036*hm;k=np.where((hd<np.where(hk<1.5,24,52))&(('sweater' in n)|('hoodie' in n)),.97,k);h-=.0035*np.exp(-((hd-np.where(hk<1.5,24,52))/3.)**2)*(('sweater' in n)|('hoodie' in n))
    if sleeved:
        # Fold the allowance to the sleeve side and topstitch it.
        d = (lo_[...,9]-.58)*.143
        fold = lo_[...,10]
        r *= (1-.91*fold[...,None])
        hi[...,3] += (.81-hi[...,3])*.82*fold
        h *= 1-.8*fold
        h += .0013*np.exp(-((d-.004)/.004)**2)-.0010*np.exp(-(d/.0029)**2)
        k = np.maximum(k,.25*h1*(np.exp(-(d/.0016)**2)+np.exp(-((d-.006)/.0013)**2)))
        hi[...,3] *= 1-.082*np.exp(-(d/.0035)**2)
    if pants:
        r*=.16
        hi[...,3]+=(.95-hi[...,3])*.6
    if src.endswith('_sweater'):
        arm=arms.smooth(.59,.94,lo_[...,9])
        r*=1-.78*arm[...,None]
        hi[...,3]+=(.94-hi[...,3])*.76*arm
        o2[:n1]+=(.94-o2[:n1])*.76*arms.smooth(.59,.94,attachment)
        h*=1-.53*arm
    if n in ('f_tee','f_shirt'):
        # Keep a little bunching where the shirt rests on the hips.
        hip=arms.smooth(1.136,1.016,hi[...,5])*arms.smooth(.55,.08,lo_[...,9])
        r*=1-.90*hip[...,None]
        h*=1-.46*hip
        hi[...,3]+=(.93-hi[...,3])*.87*hip
        o2[:n1]+=(.93-o2[:n1])*.85*arms.smooth(1.125,1.015,low)*arms.smooth(.55,.08,attachment)
    if top and fem:
        x,y,z=hi[...,4:7].transpose(2,0,1)
        bib=arms.smooth(.025,.097,x)*arms.smooth(.158,.112,abs(z))*arms.smooth(.991,1.110,y)*arms.smooth(1.357,1.30,y)
        r*=1-.98*bib[...,None]
        hi[...,3]+=(.96-hi[...,3])*.85*bib
    if 'scrub' in n:
        band=(hk<1.5)*arms.smooth(24,20,hd)
        h+=.0021*band
        hi[...,3]*=1-.165*band
        # A clipped card on the breast pocket.
        x,y,z=hi[...,4:7].transpose(2,0,1)
        u=z+.067+.064*(y-1.221)
        card=arms.smooth(.026,.024,abs(u))*arms.smooth(.036,.034,abs(y-1.221))*(x>.095)
        # A small silhouette and two lines, never a real identity.
        photo=(abs(u-.010)<.010)*(abs(y-1.220)<.012)
        head=(np.hypot(u-.010,y-1.223)<.005)|(np.hypot(u-.010,y-1.207)<.009)
        print_=(abs(u+.010)<.009)*((abs(y-1.227)<.0017)|(abs(y-1.220)<.0016))
        print_|=(abs(u)<.020)*(abs(y-1.199)<.0028)
        ink=np.where(photo,np.where(head,.41,.57),np.where(print_,.49,.68))
        k=np.where(card>.5,np.where(y>1.237,.465,ink),k)
        h+=.0028*card
        h+=.0013*arms.smooth(.007,.005,abs(u))*arms.smooth(.010,.008,abs(y-1.256))*(x>.095)
    if 'tee' in src:
        # The new cuff is rounder than the scanned cloth above it.
        turn=arms.smooth(.148,.186,abs(hi[...,6]))*arms.smooth(62,14,hd)*(hk>2.5)
        r*=1-.96*turn[...,None]
        hi[...,3]+=(.94-hi[...,3])*.8*turn
    if leaf is not None:
        pressed=arms.smooth(1.366,1.403,hi[...,5])*arms.smooth(.139,.112,abs(hi[...,6]))
        r*=1-.81*pressed[...,None]
        h*=1-.73*pressed
        hi[...,3]+=(.97-hi[...,3])*.78*pressed
        o2[:n1]+=(.96-o2[:n1])*.8*leaf
        # The drape was baked with the arms out. Let the posed arm shade the cloth.
        soft=arms.smooth(.075,.153,abs(hi[...,6]))
        shoulder=soft*arms.smooth(1.105,1.229,hi[...,5])
        r*=(1-.44*soft-.39*shoulder)[...,None]
        hi[...,3]+=(.93-hi[...,3])*(.38*soft+.53*shoulder)
        sleeve=arms.smooth(.075,.153,abs(Y[:,2]))
        o2[:n1]+=(.93-o2[:n1])*sleeve*(.34+.53*arms.smooth(1.105,1.229,low))
    if n.endswith('_tee'):
        neck=arms.smooth(1.316,1.38,hi[...,5])*arms.smooth(.148,.108,abs(hi[...,6]))
        r*=1-.97*neck[...,None]
        h*=1-.88*neck
        hi[...,3]+=(.90-hi[...,3])*.68*neck
    h[~hit]=0;gy,gx=np.gradient(gaussian_filter(h,.6));r[...,0]-=gx*S/metre;r[...,1]-=gy*S/metre
    if 'puffer' in n:b_,_=rolls(hi[...,4:7]);hi[...,3]*=1-.55*np.exp(-(b_/.24)**2)*np.clip((1.45-hi[...,5])/.03,0,1)
    im=np.concatenate([np.clip(r,-.95,.95)*.5+.5,hi[...,3:4],k[...,None]],-1);im,_=fill(im,hit,10);ti=tex(n,im,2.5)
    zk,zd=hems(Y,g['F1']);zone=np.full(len(Y),63.)
    # A vest shares the coat and its armhole so the shirt cannot break through.
    if n[2:] in ('tee','sweater','parka'):zone=255*attachment
    dl,_,_=follow(Y,fem,deltas,14,.02)
    # pressed flat where the drape is noisier than the coarse mesh can hold
    if 'hoodie' in n:METRE[n]=metre;return   # the sweater with another map
    if 'tee' in src:
        o2[:n1]+=(.93-o2[:n1])*.85*(zk==3)*arms.smooth(.062,.009,zd)
    F,T,ao=g['F1'],g['T1'],o2[:n1]
    if src.endswith('_sweater'):
        Y,F,T,w,dl,ao,zone=turnback(Y,F,T,w,dl,ao,zone,fem)
    imp=None if leaf is None else 1+5*leaf
    if n.endswith('_tee'):
        Y,F,T,UV1,w,dl,ao,zone=crewneck(Y,F,T,UV1,w,dl,ao,zone)
        imp=np.r_[np.ones(n1),np.full(len(Y)-n1,12.)]
    if pants:
        trouserhem(Y,F,w,dl)
        imp=1+5*arms.smooth(.162,.107,Y[:,1])
    p=part(n,Y,F,T,UV1,w,dl,want,imp,ao,zone,tex=ti,kind=4);p['metre']=metre;return p
for n in [*c.P,'m_scrub','f_scrub','m_puffer','f_puffer','m_hoodie','f_hoodie']:garment_part(n,[5200,1500,440,120] if 'jean' in n or 'trous' in n or 'skirt' in n else [6200,1900,560,150])
def neckwear(size,lo,span):
    # Follow the fold around the knot on the suit's UV island, before reduction.
    from PIL import ImageDraw
    edge=np.array([[.399,.926],[.410,.922],[.408,.913],[.410,.895],
                   [.402,.886],[.398,.873],[.388,.852],[.374,.835],
                   [.361,.818],[.365,.850],[.367,.868],[.371,.876],
                   [.382,.893],[.382,.905],[.386,.912],[.398,.918]])
    p=((edge-lo)/span*.984+.008)*size*4
    mask=Image.new('L',(size*4,size*4))
    ImageDraw.Draw(mask).polygon([tuple(v) for v in p],255)
    return np.asarray(mask.resize((size,size),Image.BOX),float)/255

def canvas(Y,w,q,ix,fem):
    # A canvas front bridges the hollow between the lapel and the pocket.
    arm=w[:,6:11].sum(1)+w[:,12:17].sum(1)
    x,y,z=Y.T
    trunk=arms.smooth(.38,.06,arm)*arms.smooth(1.406,1.294,y)*arms.smooth(.883,1.014,y)
    p=Y.copy()
    if fem:
        # Start from the same cut, with room for the chest and hips.
        V0,V,o,M,B=c.body(0)
        X=rig.G(q.fit(V0)*.1)[ix]
        X[:,1]-=o
        plain=rig.skin(X,c.bind(X,V),M)
        plain[:,0]+=.020*arms.smooth(.018,.120,plain[:,0])*arms.smooth(1.005,1.201,y)
        plain[:,2]*=1+.045*arms.smooth(1.195,1.,y)
        p+=.92*trunk[:,None]*(plain-Y)
    waist=trunk*arms.smooth(1.30,1.17,y)
    p[:,2]*=1+.050*waist
    p[:,0]+=waist*.007*arms.smooth(.018,.096,x)
    return p

def still(n,fem,src,root,want,second=None,grow=0,deltas=('heavy','thin','musc','old')):  # tailored things that need no drape. second: uv patches of another colour, their zone is 128 and up
    q,ix,F,T=c.piece(src,root);V0,V,o,M,B=c.body(fem);X=rig.G(q.fit(V0)*.1)[ix];X[:,1]-=o;w=c.bind(X,V)
    F=[list(map(int,f)) if len(f)==4 else list(map(int,[*f,f[-1]])) for f in F];T=[list(t) if len(t)==4 else [*t,t[-1]] for t in T]
    if grow:X=X+c.normals(X,F)*grow
    Y=rig.skin(X,w,M);from comp import comps
    if 'suit' in n:Y=canvas(Y,w,q,ix,fem)
    elif fem:Y=evened(Y,weld(F,T)[0],1)
    low=Y[:,1];a=np.clip((.955-low)/.10,0,1);zz=np.clip(.5+Y[:,2]/.17,0,1);v=np.zeros_like(w);v[:,BI['thighL']]=1-zz;v[:,BI['thighR']]=zz;hand=(w[:,[BI[q_+s_] for q_ in('uarm','uarm2','farm','farm2','hand') for s_ in 'LR']].sum(1)>.3);a=np.where(hand,0,a)*.6;w=w*(1-a[:,None])+v*a[:,None]
    ft,tt=weld(F,T);zk,zd=hems(Y,F);zone=np.full(len(Y),62.)
    if second:
        u=comps(len(q.VT),T);sel=second(np.array([[*Y[f].mean(0),u[t[0]]] for f,t in zip(F,T)]));vs=np.zeros(len(Y))
        for f,k in zip(F,sel):
            if k:vs[f]=k
        if 'suit' in n:
            # Give the entire shirt front the tie dye. The map cuts out its exact shape.
            for f,t in zip(F,T):
                if u[t[0]]==8521:vs[f]=2
        zone=np.where(vs>0,127+vs,zone)
    occ=Y[ft];o2=opened(Y,nor(Y,ft),occ,72,.08)
    UV=q.VT.copy();ut=np.unique(tt);lo=UV[ut].min(0);sz=(UV[ut].max(0)-lo).max();UV=(UV-lo)/sz*.984+.008
    ar=np.linalg.norm(np.cross(Y[ft[:,1]]-Y[ft[:,0]],Y[ft[:,2]]-Y[ft[:,0]]),axis=1).sum();e=UV[tt];au=np.abs((e[:,1,0]-e[:,0,0])*(e[:,2,1]-e[:,0,1])-(e[:,1,1]-e[:,0,1])*(e[:,2,0]-e[:,0,0])).sum()
    S=512;aom,hit=raster(S,UV,tt,o2[ft][...,None]);nm=glob.glob(mh.R+f'/pack/clothes/{src}/*_normal.png');r=np.full((S,S,2),.5)
    if nm:
        a_=np.asarray(Image.open(nm[0]).convert('RGB').resize((2048,2048),Image.BOX),float)/255;yy,xx=np.meshgrid((np.arange(S)+.5)/S,(np.arange(S)+.5)/S,indexing='ij');uu=(xx-.008)/.984*sz+lo[0];vv=(yy-.008)/.984*sz+lo[1];r=a_[np.clip(((1-vv)*2048).astype(int),0,2047),np.clip((uu*2048).astype(int),0,2047)][...,:2]
    im=np.concatenate([r,aom[...,:1],np.zeros((S,S,1))],-1)
    if 'suit' in n:
        tie=neckwear(S,lo,sz)
        # Shirt, tie and cuffs share a material. Keep the lapels crisp.
        shirt,_=raster(S,UV,tt,(u[tt][...,None]==8521).astype(float))
        im[...,0]=tie
        im[...,1]=shirt[...,0]
    im,_=fill(im,hit,10);ti=tex(n,im,1.9);dl,_,_=follow(Y,fem,deltas,14,.02)
    p=part(n,Y,F,T,UV,w,dl,want,None,o2,zone,tex=ti,kind=4);p['metre']=(ar/au)**.5;return p
def suit2(c_):k=np.zeros(len(c_));q=np.isin(c_[:,3],(8521,8499));k[q]=1;k[(c_[:,3]==8521)&(abs(c_[:,2])<.021)&(c_[:,1]<1.425)]=2;return k
for f_,s_ in((0,'m'),(1,'f')):
    still(s_+'_suit',f_,'male_elegantsuit01',7262,[6600,2000,560,150],suit2)
    still(s_+'_jacket',f_,'male_casualsuit05',[917,1630,1350],[6600,3400,1000,200],lambda c_:np.isin(c_[:,3],(2516,2578,2819,2821)).astype(float))
def strands(image, mask, style):
    # Follow the grain of the comb marks, including where a part changes direction.
    from scipy.ndimage import map_coordinates
    # Suppress the studio highlights painted across the grain.
    gy,gx=np.gradient(gaussian_filter(image,.52)-gaussian_filter(image,2.3))
    angle=.5*np.arctan2(gaussian_filter(-2*gy*gx,3.),gaussian_filter(gy*gy-gx*gx,3.))
    fx,fy=np.cos(angle),np.sin(angle)
    rng=np.random.default_rng(74)
    noise=rng.standard_normal(image.shape)
    length=4 if style=='afro01' else 7 if style=='short02' else 12
    flow=noise.copy()
    for direction in (-1,1):
        y,x=np.indices(image.shape,dtype=float)
        dx,dy=fx*direction,fy*direction
        for i in range(length):
            y+=dy
            x+=dx
            flow+=map_coordinates(noise,[y,x],order=1,mode='nearest')
            nx=map_coordinates(fx,[y,x],order=1,mode='nearest')
            ny=map_coordinates(fy,[y,x],order=1,mode='nearest')
            sign=np.where(dx*nx+dy*ny<0,-1,1)
            dx,dy=nx*sign,ny*sign
    flow-=gaussian_filter(flow,4)
    # A tangent has no preferred sign. Store its direction over half a circle.
    return np.where(mask,np.clip(.5+.21*flow/max(flow[mask].std(),1.e-4),0,1),.5), .5+angle/np.pi

def fringe(X,F,style):
    x,y,z=X.T
    if style=='short02':
        # The curled fringe has no open border. Follow its lower contour.
        ang=np.arctan2(z,x-.036)
        bins=np.clip(np.rint(ang*39).astype(int)+128,0,256)
        bottom=np.full(257,2.)
        np.minimum.at(bottom,bins,y)
        from scipy.ndimage import minimum_filter1d
        near=gaussian_filter(minimum_filter1d(bottom,5),1.25)[bins]
        edge=arms.smooth(.008,.067,x)*arms.smooth(1.516,1.570,y)
        return np.clip(.8+770*(y-near-.005)+63*(1-edge),1,63)
    return brow(X,F)

for n in ('short01','short02','short04','afro01','ponytail01'):
    fem=int(n=='ponytail01')
    q=mh.Clo(glob.glob(mh.R+f'/pack/hair/{n}/*.mhclo')[0])
    V0,V,M,_=zero(fem)
    X=rig.G(q.fit(V0)*.1);X[:,1]-=V0[:13380,1].min()*.1;w=np.eye(len(rig.B))[np.full(len(X),BI['head'])];X=rig.skin(X,w,M)
    lowr=arms.smooth(1.516,1.324,X[:,1])[:,None];ch=np.eye(len(rig.B))[np.full(len(X),BI['chest'])];w=w*(1-lowr)+ch*lowr   # long hair lies on the shoulders
    only=np.zeros(19158,bool);only[:13380]=(HEADW>.6)&(P0[fem][:13380,1]>1.45);dl,_,_=follow(X,fem,[k for k in face if k not in('blink','open','smile','purse','browmove','eyefold','eyebag')and k[:3] not in('lip','eye','mou','nos')],12,.02,only)
    dl={k:v for k,v in dl.items() if np.abs(v).max()>.0015};dl['fem']=(D['fem'][0][:1]*0+follow(X,fem,('fem',),12,.02,only)[0]['fem'])*(1 if not fem else 1)
    if fem:X=X-dl['fem']   # kept as on a man, like all that both wear
    a=np.asarray(Image.open(glob.glob(mh.R+f'/pack/hair/{n}/*diffuse.png')[0]).convert('RGBA').resize((512,512),Image.LANCZOS),float)[::-1]/255
    lum=a[...,:3]@[.3,.5,.2]
    al=a[...,3]
    msk=al>.5
    mid=np.median(lum[msk])
    lum=np.clip(.5+(lum-mid)/(4*lum[msk].std()+1e-6),0,1)
    l2,_=fill(lum[...,None],msk,12)
    base=np.where(msk,lum,l2[...,0])
    comb,angle=strands(base,msk,n)
    ti=tex(n,np.stack([.5+.43*(base-.5),al,comb,angle],-1),1.03)
    f,t=[list(x) for x in q.F],[list(x) for x in q.FT]
    faces_=weld(f,t)[0]
    r=opened(X,nor(X,faces_),X[faces_],48,.05)
    ao=.69+.31*r
    part(n,X,f,t,q.VT%1.0000001,w,dl,[5200,2400,760,200],None,ao,fringe(X,f,n),tex=ti,kind=6,two=1)

exec(open(H+'/locks.py').read())
q=mh.Clo(mh.R+'/pack/eyelashes/eyelashes02/eyelashes02.mhclo');V0,V,M,_=zero(0);X=rig.G(q.fit(V0)*.1);X[:,1]-=V0[:13380,1].min()*.1;X=rig.skin(X,np.eye(len(rig.B))[np.full(len(X),BI['head'])],M)
a=np.asarray(Image.open(mh.R+'/pack/eyelashes/eyelashes02/eyelashes02.png').convert('RGBA').resize((512,512),Image.BOX),float)[::-1,:,3]/255
ti=tex('lashes',np.stack([np.full((512,512),.4),np.clip(gaussian_filter(a,.7)*2.2,0,1)],-1),3.)
part('lashes',X,[list(f) for f in q.F],[list(f) for f in q.FT],q.VT,np.eye(len(rig.B))[np.full(len(X),BI['head'])],{n:(both(n,q.I)*q.W[:,:,None]).sum(1) for n in face},[368,200,30,4],tex=ti,kind=6,two=1)
