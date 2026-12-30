# Sections of a last in mm from the ankle, then the welt, padding and laces.
def footwear(name, style):
    trainer, high, chelsea = style == 3, style == 4, style == 5
    derby, boot = style == 1 or chelsea, style == 2
    length = np.array([-78,-76,-71,-63,-51,-35,-12,4,25,42,50,58,67,76,86,98,111,125,138,153,167,179,188,194,197])
    width = np.array([6,16,26,34,40,43,44,43,43,44,45,46,47,48,50,51,53,54,54,53,49,43,35,23,9])
    width = width*(.948 if derby else 1.035 if boot else 1)
    heights = [
        [46,66,85,91,91,89,83,84,92,104,106,102,97,91,84,78,71,66,64,62,60,58,55,47,39],
        [36,56,72,81,83,81,77,77,83,96,98,94,88,82,75,68,60,54,50,47,45,43,40,34,28],
        [48,86,129,147,150,150,149,148,147,146,143,132,114,104,94,84,76,70,66,64,63,62,59,53,45],
        [48,67,84,95,99,96,94,89,94,109,111,107,101,94,88,79,69,63,61,59,57,55,52,47,39],
        [46,83,119,139,148,151,148,146,151,153,149,136,117,101,91,82,74,66,60,58,57,56,55,47,39],
        [44,82,114,139,155,159,159,156,152,144,131,114,99,87,78,69,62,57,53,50,47,44,40,34,28]
    ][style]
    def section(x):
        toe = max(0,(x-125)/72)**2
        heel = np.clip((-x-3)/42,0,1)
        arch = np.clip((64-x)/60,0,1)
        lift = (11 if not derby else 8)*toe + max(0,(-50-x)/28)**2*3
        if derby or boot:
            lift += (10 if derby else 6)*min(arch,1-heel)
        sole = (14+10*arch if derby else 26+5*arch if boot else 22+6*arch)+toe*7
        if trainer:
            lift+=toe*5
            sole+=4+7*arch+2*np.sin(x*.08)
        if high:sole+=3
        w = np.interp(x,length,width)
        mid = np.interp(x,[-78,0,48,108,137,197],[0,0,3,1,-2,-9])
        return lift,sole,w,mid,np.interp(x,length,heights)

    V,F,UV,zone = [],[],[],[]
    def piece(rows,mark,reverse=False):
        first=len(V)
        v,f,_,_=grid(np.array(rows,float),turn=reverse)
        V.extend(v)
        F.extend([[i+first for i in face] for face in f])
        UV.extend(v[:,[0,2]]+[90,80])
        zone.extend(np.broadcast_to(mark,len(v)))

    # Leave a lip on both edges of the sole.
    rows, marks = [],[]
    for x in length:
        low, sole, w, mid, top = section(x)
        lip = min(4,w*.22)
        half = [(low,w-lip),(low+2,w),(sole-2,w),(sole,w-.6),(sole+1,w-lip),
                (sole+(top-sole)*.36,w*.94),(sole+(top-sole)*.69,w*.86),
                (sole+(top-sole)*.90,w*.67),(sole+(top-sole)*.977,w*.39)]
        profile = [(y,mid+r) for y,r in half]+[(top,mid)]+[(y,mid-r) for y,r in reversed(half)]
        rows.append([(x,y,z) for y,z in profile])
        marks.extend([32+y-sole for y,z in profile])
    piece(rows,marks)
    nc=len(rows[0])
    for start in (0,len(V)-nc):
        # Fan from the middle of the back or toe.
        centre=len(V)
        V.append(np.mean(V[start:start+nc],axis=0))
        UV.append(np.mean(UV[start:start+nc],axis=0))
        zone.append(np.mean(zone[start:start+nc]))
        for i in range(nc):
            f=[centre,start+i,start+(i+1)%nc]
            F.append(f[::-1] if start else f)

    # The padding sits over the top edge, the ribbed sock tucks into it.
    a=np.linspace(0,2*np.pi,18,endpoint=False)
    ca,sa=np.cos(a),np.sin(a)
    def ring(x,y,rx,rz):
        return np.stack([x+ca*rx,y+ca*0,sa*rz],1)
    edge=np.interp(-7+ca*48,length,heights)-4*sa**2
    piece([ring(-7,edge+h,rx,rz) for h,rx,rz in
           [(-12,50,36),(1,50,36),(5,47,34),(3,44,31),(-13,42,30)]],236)
    start=len(V)
    sock=[(55,37,28),(98,38,29),(135,40,31),(164,41,32),(171,42,33),(178,42,33),(179,28,21)]
    piece([ring(-6,y,rx,rz) for y,rx,rz in sock],196)
    for i in range(start,len(V)):
        UV[i]=[a[(i-start)%len(a)]*37,V[i][1]]

    # Alternating over and under, with both ends sunk into the facing.
    def cord(path):
        path=np.array(path)
        v=np.gradient(path,axis=0)
        v/=np.linalg.norm(v,axis=1,keepdims=True)
        side=np.cross(v,[0.,1.,0.])
        side/=np.linalg.norm(side,axis=1,keepdims=True)
        up=np.cross(side,v)
        e=side*(1.45 if derby else 2.55)
        d=up*(1.10 if derby else 1.55)
        piece(np.stack([path+e,path+d,path-e,path-d],1),216)

    holes = [50,64,78,92] if derby else np.linspace(50,115,7 if boot or high else 6)
    if chelsea:holes=[]
    sides=() if chelsea else (-1,1)
    for x0,x1 in zip(holes,holes[1:]):
        for sign in sides:
            path=[]
            for t in np.linspace(0,1,5):
                x=x0+(x1-x0)*t
                _,sole,w,mid,top=section(x)
                z=sign*(2*t-1)*(17 if derby else 20)
                arch=1-(2*t-1)**2
                y=top-(top-sole)*.16*(z/w)**2-3+(5.3+sign*1.55)*arch
                path.append([x,y,z])
            cord(path)
    # A bow sits on the tongue. Its free ends turn down with the instep.
    for sign in sides:
        loop=np.array([[50,0,20],[50,5,10],[53,7,0],[46,9,13],[42,11,30],
                       [47,9,39],[53,8,37],[57,8,25],[56,10,12],[50,11,1],
                       [54,10,-5],[64,8,-12],[81,7,-21],[94,3,-28]],float)
        loop[3:9,1]-=[1,2.5,3.3,3.5,2,1]
        loop[-2:,1]-=[1.5,2.5]
        loop[:,2]*=sign*(.76 if derby else 1)
        loop[:,0]+=(sign-1)*np.sin(np.arange(len(loop))*.8)*2
        for k,(x,h,z) in enumerate(loop):
            _,sole,w,mid,top=section(x)
            loop[k,1]+=top-2.5-(top-sole)*.20*(z/w)**2+sign*.94
        cord(loop)
    V=np.array(V)/1000
    zone=np.array(zone)
    # The two shoes turn out with the feet in the standing pose.
    x,y,z=V.T
    A=np.arctan(.12)
    u=x*np.cos(A)-z*np.sin(A)
    v=.102+x*np.sin(A)+z*np.cos(A)
    u=np.where(zone==196,x,u)
    v=np.where(zone==196,.102+z,v)
    P=np.concatenate([np.stack([u-.005,y,v*s],1) for s in (1,-1)])
    F=F+[[i+len(V) for i in reversed(f)] for f in F]
    UV=np.tile(np.array(UV)*.005,(2,1))
    zone=np.tile(zone,2)
    w=np.zeros((len(P),len(rig.B)))
    for s,k in [(1,'R'),(-1,'L')]:
        use=P[:,2]*s>0
        ankle=np.clip((P[use,1]-.083)/.070,0,1)*np.clip((.099-P[use,0])/.052,0,1)
        w[use,BI['shin'+k]]=ankle
        w[use,BI['foot'+k]]=1-ankle
    faces=weld(F,F)[0]
    ao=opened(P,nor(P,faces),P[faces],48,.035)
    imp=np.where(zone==216,2.0,np.where((zone==196)&(P[:,1]>.170),6.,np.where(abs(zone-32)<1.5,4.,1.)))
    part(name,P,F,F,UV,w,{},[3020,700,180,60],imp,.26+.74*ao,zone,kind=5)

for style_,name_ in enumerate(('runner','shoe','boot','trainer','highTop','chelsea')):
    footwear(name_,style_)
