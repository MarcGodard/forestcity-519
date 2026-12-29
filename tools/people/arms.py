# Extra frames in BodyKit::frames, after the MakeHuman bones on each side.
import numpy as np
import rig

EXTRA = 8

def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0, 1)
    return t*t*(3-2*t)

def armhole(w, F):
    # Follow the cloth round the armpit. A radius search joins the two sides.
    a = w[:,6:11].sum(1) + w[:,12:17].sum(1)
    edges = np.concatenate([F[:,[0,1]], F[:,[1,2]], F[:,[2,0]]])
    i, j = np.concatenate([edges, edges[:,::-1]]).T
    n = np.maximum(1, np.bincount(i, minlength=len(a)))
    for _ in range(5):
        a = .45*a + .55*np.bincount(i, weights=a[j], minlength=len(a))/n
    return a

def bind(P, w, fem):
    # Interpolate along the bones, independent of creases in the skin weights.
    pose = rig.stand(fem)
    out = np.pad(w, ((0,0),(0,EXTRA)))
    for side in range(2):
        b = rig.BI['uarm'+'LR'[side]]
        cap = len(rig.B) + 4*side
        a = w[:,b:b+5].sum(1)
        if not np.any(a): continue
        sh = rig.SHR if side else rig.SHL
        S, E, H = pose[sh:sh+3]
        u, f = rig.n_(E-S), rig.n_(H-E)
        d = (P-E) @ rig.n_(u+f)
        inner = smooth(-.028,.035,(P-E) @ rig.n_(f-u))
        # The point of the elbow rolls halfway. The inside folds over a longer span.
        width = .055+.043*inner
        upper = smooth(0,width,-d)
        lower = smooth(0,width,d)
        out[:,cap+1] = a*(1-upper-lower)
        twist = smooth(.049,.222,(P-S) @ u)
        shoulder = .88*smooth(.109,.005,(P-S) @ u)
        out[:,cap] = a*upper*shoulder
        out[:,b] = a*upper*(1-shoulder)*(1-twist)
        out[:,b+1] = a*upper*(1-shoulder)*twist
        roll = np.clip(((P-E) @ f - .048) / .050, 0, 4)
        for i, bone in enumerate([b+2, cap+2, b+3, cap+3, b+4]):
            out[:,bone] = a*lower*np.maximum(0,1-np.abs(roll-i))
    return out

def sleeve(Y, F, w):
    a = armhole(w, F)
    # Keep the armhole still enough for the stitching, even in a loose coat.
    pit = np.exp(-((Y[:,1]-1.233)/.088)**2 - ((np.abs(Y[:,2])-.157)/.062)**2)
    v = w.copy()
    for side in range(2):
        b = rig.BI['uarm'+'LR'[side]]
        use = ((Y[:,2]>0)==side)
        weight = np.where(use, smooth(.015,.974,a), 0.)
        v[:,b:b+5] = 0
        v[:,b] = weight
    rest = np.r_[0:6,11,17:w.shape[1]]
    rem = 1-v[:,6]-v[:,12]
    n = v[:,rest].sum(1)
    v[:,rest] *= (rem/np.maximum(n,1.e-8))[:,None]
    v[:,rig.BI['chest']] += np.maximum(0,1-v.sum(1))
    return v, a, pit

def ease(Y, F, pit, borders):
    # Keep the edge of a short sleeve round while easing the folds behind it.
    edges = np.concatenate([F[:,[0,1]], F[:,[1,2]], F[:,[2,0]]])
    i, j = np.concatenate([edges, edges[:,::-1]]).T
    n = np.maximum(1, np.bincount(i, minlength=len(Y)))[:,None]
    k = .65*pit[:,None]
    for loop in borders:
        k[loop] = 0.
    for _ in range(10):
        acc = np.zeros_like(Y)
        np.add.at(acc, i, Y[j])
        Y += k*(acc/n-Y)

def cuff(Y, F, borders, fem):
    # Ease the cut edge to a sloping plane. Carry that change up the sleeve.
    edges = np.concatenate([F[:,[0,1]], F[:,[1,2]], F[:,[2,0]]])
    i, j = np.concatenate([edges, edges[:,::-1]]).T
    n = np.maximum(1, np.bincount(i, minlength=len(Y)))[:,None]
    pose = rig.stand(fem)
    move = np.zeros_like(Y)
    fixed = np.zeros(len(Y), bool)
    for loop in borders:
        p = Y[loop]
        if abs(p[:,2].mean()) < .125 or len(loop)<10: continue
        sh = rig.SHR if p[:,2].mean()>0 else rig.SHL
        S = pose[sh]
        u = rig.n_(pose[sh+1]-S)
        d = (p-S) @ u
        r = p-S-d[:,None]*u
        out = r[:,2]*np.sign(S[2])
        edge = .158-.09*out if fem else .141-.18*out
        # The front and back need more room for the biceps.
        radius = np.linalg.norm(r,axis=1)
        target = (.048 if fem else .052)+.007*(r[:,0]/radius)**2
        move[loop] = (edge-d)[:,None]*u + r*(np.maximum(.002,target-radius)/radius)[:,None]
        fixed[loop] = True
    for _ in range(36):
        acc = np.zeros_like(Y)
        np.add.at(acc, i, move[j])
        move[~fixed] = .985*(acc/n)[~fixed]
    Y += move

def under(P, D, ao):
    # End each arm inside the cuff. Keep a short length in shadow for views up it.
    for side in range(2):
        sh = rig.SHR if side else rig.SHL
        for fem in (1,0):
            S,E = rig.stand(fem)[sh:sh+2]
            u = rig.n_(E-S)
            p = P + (D['fem'] if fem else 0)
            d = (p-S) @ u
            r = p-S-d[:,None]*u
            k = smooth(.169 if fem else .148,.071,d) * ((p[:,2]>0)==side)
            if fem:
                D['fem'] -= r*(.68*k[:,None])
            else:
                P -= r*(.68*k[:,None])
                D['fem'] += r*(.68*k[:,None])
                ao *= 1-.97*k


def cradle(base, delta, weights):
    # Palm coordinates as in BodyKit::palm. Keep the middle fingers behind the phone.
    j = rig.stand(False)
    for q,side in enumerate(('.L','.R')):
        s = 1 if q else -1
        a = rig.SHR if q else rig.SHL
        wrist = j[a+2]
        palm = rig.n_(j[rig.PMR if q else rig.PML]-wrist)
        along = rig.n_(rig.proj(wrist-j[a+1],palm))
        across = np.cross(along,palm)*s
        for f in range(1,6):
            w = np.zeros(len(base))
            for k in range(1,4):
                for i,b in weights[f'finger{f}-{k}'+side]:
                    if i<13380: w[i] += b
            use = w>.001
            p = base[use]+delta[use]-wrist
            x, y, z = p@across, p@along, p@palm
            if f in (3,4):
                dz = -np.maximum(0,z-.0265)*smooth(.166,.151,y)
                dx = .004*(1 if f==3 else -1)*smooth(.093,.15,y)
            elif f==1:
                # The thumb rests on the glass.
                dx = -.017*smooth(.052,.096,y)
                dz = -.014*smooth(.05,.10,y)
            else:
                dx = (.003 if f==2 else -.005)*smooth(.074,.119,y)
                dz = .004*smooth(.111,.14,y)
            delta[use] += w[use,None]*(dx[:,None]*across+dz[:,None]*palm)


def around(base, delta, weights, cup):
    # Seat the pads against the taper of the cup or the handle across the palm.
    j = rig.stand(False)
    for q,side in enumerate(('.L','.R')):
        a = rig.SHR if q else rig.SHL
        wrist = j[a+2]
        palm = rig.n_(j[rig.PMR if q else rig.PML]-wrist)
        along = rig.n_(rig.proj(wrist-j[a+1],palm))
        across = np.cross(along,palm)*(1 if q else -1)
        for f in range(1,6):
            w = np.zeros(len(base))
            for k in range(1,4):
                for i,b in weights[f'finger{f}-{k}'+side]:
                    if i<13380: w[i] += b
            use = w>.001
            p = base[use]+delta[use]-wrist
            x,y,z = p@across,p@along,p@palm
            if cup:
                # The forearm rises towards the upright cup. The thumb opposes the index.
                if f==1:
                    tip = smooth(.032,.094,y)
                    p += tip[:,None]*(palm*.014-along*.036)
                elif f>2:
                    p += smooth(.007,.050,z)[:,None]*(palm*.005+along*.007)
                axis = rig.n_(across+.38*along)
                centre = along*.076+palm*.054
                rad = .030+.067*x
            else:
                axis = across
                centre = along*.081+palm*.033
                rad = .010
            v = p-centre
            r = v-(v@axis)[:,None]*axis
            d = np.linalg.norm(r,axis=1)
            push = np.clip(rad-d,0,.019)/np.maximum(d,.003)
            delta[use] += w[use,None]*(p+r*push[:,None]-(base[use]+delta[use]-wrist))


def rim(base, delta, weights):
    # Fingers under the tray. The thumb hooks over the lip.
    j = rig.stand(False)
    for q,side in enumerate(('.L','.R')):
        a = rig.SHR if q else rig.SHL
        wrist = j[a+2]
        palm = rig.n_(j[rig.PMR if q else rig.PML]-wrist)
        along = rig.n_(rig.proj(wrist-j[a+1],palm))
        across = np.cross(along,palm)*(1 if q else -1)
        for f in range(1,6):
            w = np.zeros(len(base))
            for k in range(1,4):
                for i,b in weights[f'finger{f}-{k}'+side]:
                    if i<13380: w[i] += b
            use = w>.001
            p = base[use]+delta[use]-wrist
            y,z = p@along,p@palm
            if f==1:
                offset = smooth(.036,.094,y)[:,None]*(-.034*across+.006*palm)
            else:
                dz = np.minimum(.023-z,0.)-.005*smooth(.086,.17,y)
                offset = dz[:,None]*palm
            delta[use] += w[use,None]*offset


def contact(base, delta, weights, pose):
    # Fit the pads in wrist space, before the hand turns on the forearm.
    j=rig.stand(False)
    for q,side in enumerate(('.L','.R')):
        a=rig.SHR if q else rig.SHL
        wrist=j[a+2]
        palm=rig.n_(j[rig.PMR if q else rig.PML]-wrist)
        along=rig.n_(rig.proj(wrist-j[a+1],palm))
        for finger in range(1,6):
            w=np.zeros(len(base))
            for k in range(1,4):
                for i,b in weights[f'finger{finger}-{k}'+side]:
                    if i<13380:w[i]+=b
            use=w>.001
            p=base[use]+delta[use]-wrist
            y,z=p@along,p@palm
            across=np.cross(along,palm)*(1 if q else -1)
            x=p@across
            if pose=='rail':
                if finger==1:
                    # Let the thumb rest on the graphic without piercing it.
                    tip=smooth(.025,.056,y)
                    off=tip[:,None]*(-.012*palm-.009*along-.007*across)
                else:
                    tip=smooth(.018,.039,z)
                    move=tip*np.maximum(0,.046-z)*smooth(.108,.09,y)
                    off=move[:,None]*palm+smooth(.015,.036,z)[:,None]*along*(.009 if finger==5 else .003)
            elif pose=='trigger' and finger==2:
                # The index lies along the side above the guard.
                off=smooth(.082,.137,y)[:,None]*(palm*np.minimum(0,.014-z)[:,None]-.004*across)
            else:
                # Radius along the palm and into the palm.
                trigger=pose=='trigger'
                ry,rz=(.023,.016) if trigger else (.018,.018)
                cy=.081+(.12*x if trigger else 0)
                cz=.037
                low=smooth(.016,.035,z)*smooth(.112,.090,y)
                if finger>=3:
                    y+=.004*low
                    z+=.015*low
                if finger==1 and trigger:
                    y-=.015*smooth(.031,.082,y)
                    z+=.009*smooth(.022,.040,z)
                    x-=.023*smooth(.037,.078,y)
                dy,dz=(y-cy)/ry,(z-cz)/rz
                push=np.maximum(0,1/np.maximum(.22,np.hypot(dy,dz))-1)
                off=x[:,None]*across+(y+ry*dy*push)[:,None]*along+(z+rz*dz*push)[:,None]*palm-p
            delta[use]+=off*w[use,None]
