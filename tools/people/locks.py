# A centre part, combed out over the temples and down the back.
# Each row follows a lock. Its two texture coordinates stay with it all the way.
def parted(name,ti=None):
    from scipy.interpolate import CubicSpline
    from scipy.ndimage import map_coordinates
    rng=np.random.default_rng(148)
    # Sections in mm, from the forehead to the nape on one side.
    sections=np.array([
        [(157,1648,0),(140,1682,0),(109,1704,0),(70,1714,0),(28,1712,0),(2,1706,0)],
        [(157,1648,22),(138,1682,25),(106,1702,27),(68,1714,26),(26,1710,19),(-11,1700,0)],
        [(152,1635,48),(129,1669,55),(92,1691,58),(44,1700,56),(0,1698,37),(-34,1684,0)],
        [(138,1609,67),(115,1644,78),(68,1665,82),(22,1677,77),(-26,1671,56),(-53,1657,0)],
        [(117,1564,78),(99,1595,88),(51,1618,99),(6,1630,92),(-38,1625,68),(-63,1619,0)],
        [(99,1514,80),(75,1535,93),(34,1552,102),(-9,1564,101),(-53,1565,74),(-70,1554,0)],
        [(65,1478,77),(36,1481,91),(7,1490,104),(-36,1498,104),(-65,1501,73),(-82,1498,0)],
        [(-5,1435,81),(-22,1431,98),(-53,1427,113),(-84,1426,104),(-102,1425,75),(-109,1428,0)],
        [(-77,1359,87),(-93,1353,102),(-112,1333,111),(-126,1324,92),(-137,1329,58),(-141,1326,0)],
        [(-116,1280,75),(-124,1254,98),(-137,1230,103),(-152,1218,89),(-158,1210,62),(-159,1213,0)],
        [(-123,1190,70),(-136,1158,96),(-144,1114,104),(-154,1103,86),(-161,1090,57),(-161,1099,0)]
    ],float)*.001
    V,F,U,A,Z=[],[],[],[],[]
    joins={}
    def sweep(side,across,along,loose):
        start=len(V)
        path=CubicSpline(np.arange(6),sections,axis=1)(across)
        P=CubicSpline(np.arange(11),path,axis=0)(along)
        s,t=np.meshgrid(across,along)
        if name!='long01':
            # Keep the change of length out of the comb and the part itself.
            cut=arms.smooth(3.6,7,t)
            turn=np.pi*(.262+.738*s/5)
            radius=.094 if name=='jaw' else .104
            tip=1.462 if name=='jaw' else 1.398
            # Turn under at the jaw, with a longer line in front of the ear.
            base=CubicSpline(np.arange(6),sections[4],axis=0)(across)
            rise=(t-4)/6
            for k in range(3):
                target=(.026+radius*np.cos(turn),tip-.008*np.cos(turn),radius*np.sin(turn))[k]
                dest=base[None,:,k]+rise*(target-base[None,:,k])
                if k==2:dest+=.010*np.sin(np.pi*rise)
                P[...,k]+=cut*(dest-P[...,k])
            P[...,1]+=arms.smooth(6,10,t)*.007*np.sin(s*4+side)
        # A slightly wandering part, without a trough running across the crown.
        P[...,2]+=side*.005*np.cos(s*.72)*arms.smooth(2,0,t)*arms.smooth(4.8,3,s)
        # Break up the outline and leave a few locks off the main body.
        free=arms.smooth(0,2,t)*arms.smooth(5,4.6,s)
        phase=s*13+side*3+.74*t
        lift=.0021*np.sin(phase)+.0016*np.cos(1.78*phase-.93*t)
        if loose: lift+=.003*np.sin(np.pi*t/10)+.002*np.sin(t*1.6+across[0])
        wave=arms.smooth(4,9,t)*np.sin(t*2.4+s*.75+side)
        P[...,2]+=free*(lift+(.007 if name=='long01' else .003)*wave)
        P[...,2]*=side
        P[...,0]+=free*(.3*lift+(.011 if name=='long01' else .003)*wave)
        P[...,1]+=free*(lift+(.023 if name=='long01' else .008)*arms.smooth(8,10,t)*np.sin(phase*1.4))
        if loose:
            P[...,0]+=free*(.007*np.cos(t*.8+phase[0,0])+.006*(1-arms.smooth(0,1,s)))
        # Both halves share a part and the centre of the back.
        index=[]
        for i,row in enumerate(P):
            for k,p in enumerate(row):
                a,b=s[i,k],t[i,k]
                v=len(V)
                if not loose and (a==5 or b==0):
                    v=joins.setdefault((a,b),v)
                index.append(v)
                V.append(p)
                U.append([.028+a*.187,.019+b*.095])
                A.append(.94-.24*np.exp(-b*4)-.08*np.cos(phase[i,k])**2)
                edge=1.2+min(a*66,(10-b)*43)
                if loose: edge=min(edge,1.8 if k in (0,len(across)-1) else 11.)
                Z.append(128 if b==0 and .0<a<3.15 else min(63,edge))
        for i in range(len(along)-1):
            for k in range(len(across)-1):
                a=i*len(across)+k
                face=[a,a+len(across),a+len(across)+1,a+1]
                if side>0:face.reverse()
                F.append(([index[z] for z in face],[start+z for z in face]))
    for side in (-1,1):
        sweep(side,np.linspace(0,5,31),np.r_[0,.083,np.linspace(.33,10,27)],False)
        for start in (.015,.16,.58,1.27,2.35,3.62,4.44):
            sweep(side,np.linspace(start,start+rng.uniform(.115,.234),3),np.linspace(.44,rng.uniform(8.7,10),17),True)
    V=np.array(V)
    # Lift the front hairline into the roots, away from the eye.
    V[:,1]+=.004*arms.smooth(.110,.149,V[:,0])*arms.smooth(1.59,1.633,V[:,1])
    if ti is None:
        x,y=np.meshgrid(np.arange(512.),np.arange(512.))
        drift=1.7*np.sin(y*.034+x*.037)+1.2*np.cos(y*.059-x*.024)+.48*np.sin(x*.144+y*.053)
        def comb(width,length):
            field=gaussian_filter(rng.standard_normal(x.shape),(length,width),mode='wrap')
            return map_coordinates(field,[y,x+drift],order=1,mode='wrap')/field.std()
        bundle=.5+.081*comb(2.1,28)+.053*comb(5,71)
        hairs=.5+.160*comb(.21,20)+.115*comb(.51,46)
        angle=.5+np.arctan(np.gradient(drift,axis=0))/np.pi
        ti=tex('long01',np.stack([bundle,np.ones_like(x),hairs,angle],-1),.72)
    w=np.zeros((len(V),len(rig.B)))
    w[:,BI['chest']]=arms.smooth(1.537,1.347,V[:,1])
    w[:,BI['head']]=1-w[:,BI['chest']]
    f,t=zip(*F)
    part(name,V,f,t,np.array(U),w,{},[4300,2140,680,180],None,np.array(A),np.array(Z),tex=ti,kind=6,two=1)
    return ti

long_map=parted('long01')
parted('jaw',long_map)
parted('shoulder',long_map)

# Noise combed round overlapping arcs. The direction map follows each curl.
def ringlets():
    rng=np.random.default_rng(176)
    y,x=np.indices((512,512),dtype=float)
    flow=np.zeros_like(x)
    for scale in (21,11,7):
        ox,oy=rng.uniform(-scale,scale,(2,2*512//scale+3,2*512//scale+3))
        u,v=(x/scale).astype(int),(y/scale).astype(int)
        near=np.full_like(x,1.e6)
        for i in range(3):
            for j in range(3):
                dx=x-(u+i-.5)*scale-.52*ox[v+j,u+i]
                dy=y-(v+j-.5)*scale-.52*oy[v+j,u+i]
                r=np.hypot(dx,dy)+.13*scale*np.sin(np.arctan2(dy,dx)+u+v)
                near=np.minimum(near,r)
        flow+=.074*np.sin(near*8/scale)+.039*np.sin(near*17/scale)
    comb,angle=strands(flow,np.ones_like(x,bool),'afro01')
    return tex('ringlets',np.stack([.46+flow,np.ones_like(x),comb,angle],-1),.85)

# A comb from forehead to nape. Fit the guides to the skull before lifting the hair.
def barber():
    from scipy.spatial import ConvexHull
    from scipy.interpolate import CubicSpline
    curl_map=ringlets()
    centre=np.array([.052,1.602,0])
    skull=Pm[HIX]
    x,y,z=skull.T
    skin=skull[(y>1.475)&((x<.079)|(y>1.61))&((abs(z)<.073)|(y>1.609))]-centre
    planes=ConvexHull(skin).equations
    bound=planes[:,:3]/-planes[:,3:]
    # Centre, halfway, temple, outside edge of each section.
    guide=np.array([
        [(147,1652,0),(138,1653,37),(119,1635,60),(86,1577,65)],
        [(136,1672,0),(125,1674,44),(98,1654,73),(72,1592,69)],
        [(89,1697,0),(83,1690,51),(75,1664,74),(58,1609,76)],
        [(39,1700,0),(38,1691,55),(36,1664,79),(35,1606,78)],
        [(-4,1683,0),(0,1677,46),(5,1644,74),(13,1588,75)],
        [(-35,1648,0),(-27,1641,40),(-15,1608,65),(7,1553,66)],
        [(-46,1605,0),(-39,1597,34),(-24,1572,54),(5,1535,58)],
        [(-35,1557,0),(-29,1551,27),(-11,1541,47),(3,1520,55)],
        [(-17,1518,0),(-13,1518,21),(-5,1517,38),(2,1516,48)]
    ])*.001
    sweep=CubicSpline([0,.39,.74,1],guide,axis=1,bc_type=((1,np.tile([0,0,.12],(9,1))),'natural'))
    smooth=arms.smooth
    for style in ('spikes','quiff','rows','crest','knot','taper','part','puff','coils','curls'):
        V,U,F,A,Z=[],[],[],[],[]
        rng=np.random.default_rng(229)
        texture=curl_map if style in ('taper','curls','coils') else long_map
        def panel(p,u,v,light,fade):
            m,n=u.shape
            j=len(V)
            V.extend(p.reshape(-1,3))
            U.extend(np.stack([u,v],-1).reshape(-1,2))
            A.extend(np.broadcast_to(light,u.shape).ravel())
            Z.extend(np.broadcast_to(fade,u.shape).ravel())
            for a in range(m-1):
                for b in range(n-1):
                    k=j+a*n+b
                    F.append([k,k+n,k+n+1,k+1])
        rows=style=='rows'
        crest=style=='crest'
        nx,ny=(101,83) if rows else (15,68) if crest else (61,55)
        s,t=np.meshgrid(np.linspace(-1,1,nx),np.linspace(0,1,ny))
        width=.206 if crest else 1.
        # The first few centimetres run into the forehead at different heights.
        if style in ('curls','coils'):
            t+=.016*(.34+np.sin(24*s)+.38*np.sin(42*s))*smooth(.11,0,t)
        d=CubicSpline(np.arange(9),sweep(abs(s[0])*width),axis=0)(np.linspace(0,8,ny))-centre
        d+=np.gradient(d,axis=0)*(t-np.linspace(0,1,ny)[:,None])[...,None]*(ny-1)
        d[...,2]*=np.sign(s)
        # Intersect the radial lines with the convex hull, clear of the ears.
        unit=d/np.linalg.norm(d,axis=-1,keepdims=True)
        radius=1/np.max(unit.reshape(-1,3)@bound.T,axis=1).reshape(s.shape)
        radius=gaussian_filter(radius,.75)
        d=unit*radius[...,None]
        side=abs(s)
        margin=np.minimum((1-side)*width*.109,np.minimum(t,1-t)*.339)
        edge=smooth(0,.012,margin)
        ridge=smooth(.92,.45,side)*smooth(.80,.31,t)
        phase=38*s+np.sin(9*t+4*s)+.6*np.sin(19*t+6*s)
        wisps=.96*np.sin(phase)+.51*np.sin(1.72*phase)+.53*np.cos(3.7*phase)
        height=6.2+wisps
        # Keep some thickness over the temple and thin out at the nape.
        height+=2.*smooth(.5,.93,side)
        height-=2.5*smooth(.75,.99,t)
        turn=t*0
        ao=.78+.16*edge+.042*wisps
        zone=np.clip(margin*1500,1,63)
        if rows:
            # Ten braids broaden over the crown, with a narrow line of scalp between.
            q=np.mod(s*5,1)-.5
            plait=2*np.pi*(t*21+abs(q)*.57+.19*np.sign(q)+s)
            cord=np.maximum(0,1-(q/.405)**2)**.5
            height=2.1+(6.9+2.2*np.cos(plait))*cord
            height*=.57+.43*smooth(0,.126,t)
            turn=.0013*np.sin(t*127+3*s)*cord
            ao=.66+.25*cord+.096*np.cos(plait)*cord
            zone=np.where((abs(q)>.49)&(margin>.004),128,zone)
        if style in ('knot','puff'):
            height+=7.*np.sin(t*np.pi)**2
            turn=-s*.008*np.sin(t*np.pi)
            height+=4*smooth(.55,.97,side)
            height+=2.2*np.sin(28*s-11*t)
        if style in ('quiff','part'):
            wave=phase+5.*np.sin(4*t)
            height+=ridge*(11+2.3*np.cos(wave))
            turn=-.014*ridge*np.sin(6*t)
            if style=='part':
                split=.44-.16*t
                turn+=.007*ridge*np.tanh((s-split)*12.)
                roll=np.exp(-((s+.12)/.37)**2)
                height-=smooth(.38,.84,side)*(4+6*ridge)
                height+=4*roll*np.exp(-((t-.092)/.141)**2)
                height-=12*np.exp(-((s-split)/.044)**2)*smooth(.42,.23,t)
                ao-=.37*np.exp(-((s-split)/.041)**2)*smooth(.38,.19,t)
            else:
                height+=14*ridge*np.exp(-((t-.128)/.13)**2)*(1-.67*side)
        if crest:
            height=5.4+.7*wisps
            zone=np.clip(margin*2100,3,32)
        if style=='spikes':
            tuft=np.sin(19*s+14*t)*np.cos(55*t+phase*.4)
            height+=ridge*(9+9*np.maximum(0,tuft)+2*wisps)
        if style in ('taper','coils','curls'):
            curl=gaussian_filter(rng.standard_normal(t.shape),(1.17,1.65))
            curl/=curl.std()
            if style=='taper':
                high=smooth(.89,.37,side)*smooth(.86,.44,t)
                height=.86+high*(12+1.86*curl+wisps)
                zone=np.minimum(zone,1.+18.*high**1.5)
            if style=='curls':
                height=9+ridge*15+3.1*curl+1.1*wisps
            if style=='coils':
                height=12+21*edge+12*ridge+5.5*curl+2*wisps
            ao+=.065*curl
        p=centre+d+unit*((height+1.7)*edge-1.7)[...,None]*.001
        # Sweep along the surface. A sideways shift alone digs through the temples.
        lateral=np.array([0.,0.,1.])-unit*unit[...,2:]
        p+=lateral*(turn*edge)[...,None]
        if style in ('quiff','part','spikes'):
            p[...,1]+=.007*edge*ridge*np.exp(-((t-.06)/.081)**2)
            p[...,0]+=.005*edge*ridge*np.cos(12*t)
        if rows:
            p[...,1]+=.0016*cord*np.sin(t*125+2*s)
        panel(p,.5+.47*s,.015+.963*t,ao,zone)
        if crest:
            # Comb from the root to the tip, fanning out along the curve of the skull.
            for k in range(-3,4):
                u,v=np.meshgrid(np.linspace(0,1,ny),np.linspace(0,1,8))
                base=centre+d[:,7+k*2]
                axis=unit[:,7+k*2]
                ends=1.-.58*smooth(.54,1,u)-.30*smooth(.21,0,u)
                lift=(.065+.008*np.sin(63*u+k)+rng.uniform(-.006,.006,ny))*ends
                height=-.005+v*lift*(1-.080*abs(k))
                tuft=base+axis*height[...,None]
                tuft[...,2]+=.001*k*v+.005*np.sin(u*83+k)*v**2
                tuft[...,2]+=.0023*np.sin(113*u-2*k)*(1-v)
                tuft[...,0]+=.008*v*np.cos(52*u+2*k)
                fade=np.minimum(37*(1-v)+1,480*np.minimum(u,1-u)+2)
                if abs(k)==3: fade*=.45
                panel(tuft,.03+.92*u,.034+.46*v,.71+.24*v,fade)
        if style in ('knot','puff'):
            # Coil the ends round the tie at the back of the head.
            u,v=np.meshgrid(np.linspace(0,1,43),np.linspace(0,1,23))
            a,b=2*np.pi*u,np.pi*v
            twist=5*a+3*b
            r=(.050+.0035*np.cos(twist)+.0024*np.sin(2*twist+b))*np.sin(b)
            h=.034*np.cos(b)
            if style=='puff':
                r*=1.40+.063*np.sin(25*a+19*b)
                h*=1.75+.12*np.cos(17*a+31*b)
            else:
                h-=.023*smooth(.40,0.,b)
            x,y=r*np.cos(a),r*np.sin(a)
            p=np.stack([-.035-.78*h+.625*x,1.680+.625*h+.78*x,y],-1)
            if style=='puff':
                p+=rng.normal(0,.0026,p.shape)*np.sin(b)[...,None]
                panel(p,.04+.91*u,.04+.67*v,.86+.083*np.cos(twist),63)
                texture=curl_map
            else:
                panel(p,.02+.52*v,.02+.96*u,.86+.083*np.cos(twist),63)
        X=np.array(V)
        w=np.zeros((len(X),len(rig.B)))
        w[:,BI['head']]=1
        part(style,X,F,F,np.array(U),w,{},[5300 if rows else 4200,1870,540,158],
             None,np.array(A),np.array(Z),tex=texture,kind=6,two=1)

barber()
