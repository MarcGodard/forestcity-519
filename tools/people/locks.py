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
