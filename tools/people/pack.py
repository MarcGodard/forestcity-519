# Writes it. All numbers little endian, everything of one sort in a row, so that zlib finds more
def u8(a):return np.asarray(a).round().clip(0,255).astype(np.uint8).tobytes()
def pl16(a):a=np.asarray(a,np.int64)&0xffff;return (a&255).astype(np.uint8).tobytes()+(a>>8).astype(np.uint8).tobytes()
def dif(a):a=np.asarray(a,np.int64);return np.diff(a,prepend=0)
# the cage: a few hundred points of the plain body of each sex and how they move with every shape. Clothes, hats and hair have no shapes of their own, they go with the points near them
CS=['fem','heavy','thin','musc','old','asian','african','fat','oval','round','square','triang','wide','tall','brow','temple']
def spread(ids,n):  # points as far from each other as can be
    q=P0[0][ids];o=[0];d=np.linalg.norm(q-q[0],axis=1)
    for _ in range(n-1):k=int(d.argmax());o.append(k);d=np.minimum(d,np.linalg.norm(q-q[k],axis=1))
    return ids[np.array(o)]
hd_=np.flatnonzero((HEADW>.6)&(P0[0][:13380,1]>1.45));bd_=np.flatnonzero(~((HEADW>.6)&(P0[0][:13380,1]>1.45))&(W[:,BI['handL']]+W[:,BI['handR']]<.5));CI=np.concatenate([spread(hd_,280),spread(bd_,560)])
out=[struct.pack('<4sHHHHHH',b'FCP3',len(PARTS),len(TEX),len(NAMES),len(rig.B)+arms.EXTRA,len(CI),len(CS))]
for f in(0,1):
    for k in range(3):out.append(pl16(dif((P0[f][CI][:,k]*8192).round())))
    for n in CS:
        v=D[n][f][CI];s_=max(np.abs(v).max()/127,1e-4);out.append(struct.pack('<Bf',NI[n],s_))
        for k in range(3):out.append((v[:,k]/s_).round().astype(np.int8).tobytes())
rep={}
for p in PARTS:
    n0=sum(map(len,out));P=p['P'];lo=P.min(0);sc=max((P.max(0)-lo).max()/65535,2e-4 if p['kind']>3 else 1e-4 if p['kind']!=2 else 2e-5);caged=p['kind'] in (4,6) and p['name']!='lashes';D_=[] if caged else [(NI[k],v) for k,v in p['D'].items() if np.abs(v).max()>2e-4]
    out.append(struct.pack('<12sBBBBBHHfffff',p['name'].encode(),p['kind'],p['two'],p['tex'],len(D_),(2 if p['name'][:2]=='f_' else 1) if caged else 0,len(P),len(p['pi']),*lo,sc,p.get('metre',1.)))
    out.append(struct.pack('<4H4H4I',*p['nv'],*p['np'],*[len(i) for i in p['idx']]))
    q=((P-lo)/sc).round().astype(np.int64)
    for k in range(3):out.append(pl16(dif(q[:,k])))
    out.append(pl16(dif(p['pi'])))
    uv=((p['uv']*2048).round()*16).clip(0,65535).astype(np.int64)
    for k in range(2):out.append(pl16(dif(uv[:,k])))
    w=arms.bind(P,p['w'],p['name'].startswith('f_'))
    # Collect the rounding error between neighbours, not in the strongest bone.
    o=np.argsort(-w,1)[:,:4];v=np.take_along_axis(w,o,1)
    v=v/v.sum(1,keepdims=True)
    b=np.diff(np.rint(np.cumsum(v,axis=1)*255).astype(int),axis=1,prepend=0)
    assert (b.sum(1)==255).all()
    order=np.argsort(-b,axis=1,kind='stable')
    o=np.take_along_axis(o,order,1);b=np.take_along_axis(b,order,1)
    o=np.where(b>0,o,0)
    for k in range(4):out.append(u8(o[:,k]));out.append(u8(b[:,k]))
    out.append(u8(p['ao']*255));out.append(u8(p['zone']))
    for i in p['idx']:out.append(pl16(dif(i)))
    for k,d in D_:
        s=max(np.abs(d).max()/127,{1:1.2e-4,2:3e-5,3:1e-4}.get(p['kind'],3.5e-4));out.append(struct.pack('<Bf',k,s))
        for a in range(3):out.append((d[:,a]/s).round().astype(np.int8).tobytes())
    rep[p['name']]=len(zlib.compress(b''.join(out)[n0:],9))
for n,im,q in TEX:
    n0=sum(map(len,out));S,_,ch=im.shape;out.append(struct.pack('<12sHBf',n.encode(),S,ch,q))
    I,J=np.meshgrid(range(8),range(8),indexing='ij');qt=q/255*(3+1.6*(I+J));order=sorted(range(64),key=lambda k:(k//8+k%8,k))
    for k in range(ch):
        b=(im[...,k]-.5).reshape(S//8,8,S//8,8).transpose(0,2,1,3);d=dctn(b,axes=(2,3),norm='ortho');z=(d/qt).round().astype(np.int64);z=z.reshape(-1,64)[:,order]
        out.append(pl16(dif(z[:,0])));out.append(z[:,1:].clip(-127,127).astype(np.int8).T.tobytes())
    out.append(struct.pack('<f',METRE.get(n,0.)));rep['map '+n]=len(zlib.compress(b''.join(out)[n0:],9))
raw=b''.join(out);zp=zlib.compress(raw,9);open(sys.argv[1],'wb').write(struct.pack('<I',len(raw))+zp)
print('names',','.join(NAMES));print('raw %.2f MB, packed %.0f KB'%(len(raw)/1e6,len(zp)/1024));print({k:round(v/1024) for k,v in rep.items()})
if os.environ.get('PREV'):
    import pickle;O=[]
    for k,l in enumerate(os.environ['PREV'].split()):
        for i,n in enumerate(l.split('+')):
            p=[q for q in PARTS if q['name']==n][0];I=p['pi'][p['idx'][0].astype(int)].reshape(-1,3);V=p['P'];O.append((np.stack([-V[:,2]+k*.42,V[:,1],V[:,0]],1),I.tolist(),0 if n=='head' else 3 if n=='eyes' else 1))
    pickle.dump(O,open(mh.R+'/p.pkl','wb'))
