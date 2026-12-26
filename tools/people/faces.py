# Maps of the face, painted by where a point lies on the plain face. Layer 0: lips, flush, beard, lines. Layer 1: four shapes of brows
print('faces');S=1024
hp=[p for p in PARTS if p['name']=='head'][0]
lipf=np.maximum(mag(['mouth/mouth-upperlip-volume-incr']),mag(['mouth/mouth-lowerlip-volume-incr']))
Fw,Tw=weld(Fh,Th);HV=Pm[HIX]-j[rig.HEAD];val=np.c_[HV,lipf[HIX],aoh]
im,hit=raster(S,UVh,Tw,val[Fw],np.hypot(Pm[HIX][:,0]-.028,Pm[HIX][:,2])[Fw]);im,hit=fill(im,hit,8)
x,y_,z_=im[...,0],im[...,1],im[...,2];az=np.abs(z_)
lv=np.flatnonzero(lipf>.4);ls=Pm[lv]-j[rig.HEAD];mouth=ls.mean(0);front=HV[np.abs(HV[:,2])<.004];nose=HV[np.argmax(np.where(HV[:,1]>-.07,HV[:,0],-1))];halfm=np.abs(ls[:,2]).max()
print('mouth',mouth.round(3),'half',halfm.round(3),'nose tip',nose.round(3),'chin',HV[HV[:,0]>.03][:,1].min().round(3))
g3=lambda c_,s:np.exp(-(((x-c_[0])/s[0])**2+((y_-c_[1])/s[1])**2+((az-c_[2])/s[2])**2))
ss=lambda a,b,v:(lambda t:t*t*(3-2*t))(np.clip((v-a)/(b-a),0,1))
lip=ss(.30,.62,gaussian_filter(im[...,3],1.2))
ny=nose[1];nb=ny-.012   # under the nose
flush=.85*g3([.06,ny-.004,.043],[.05,.022,.022])+.75*g3([nose[0],ny,0],[.03,.014,.014])+.35*g3([.08,mouth[1]-.034,0],[.04,.014,.018])+.9*ss(.070,.080,az)*ss(-.05,-.035,y_)*ss(.035,.02,y_)+.35*g3([.075,.0,.032],[.03,.012,.018])+.2*g3([.06,.05,0],[.05,.02,.05])+.38*g3([.075,-.0165,.031],[.03,.0055,.013])
top=np.interp(az,[0,.012,.026,.040,.058,.068,.078],[nb+.002,nb,nb-.010,nb-.016,nb-.006,.012,.018]);beard=ss(.004,-.005,y_-top)*ss(-.150,-.128,y_)*(1-ss(.2,.45,gaussian_filter(im[...,3],1.5)))*ss(.0,.022,x+.6*np.clip(-.05-y_,0,.05))
beard*=1-.55*g3([.08,mouth[1]-.016,.0135],[.05,.006,.009])
# lines that come with age: brow, crow's feet, from the nose to the mouth, under the eyes, the neck
rng=np.random.default_rng(5);ln=np.zeros((S,S))
wob=lambda k,a:a*np.sin(z_*k+k)+a*.6*np.sin(z_*k*2.3+1.7*k)
for k,yy in enumerate((.034,.042,.051,.060)):ln+=.62*np.exp(-((y_-yy-wob(60+9*k,.0010)-.0035*np.cos(z_*48))/.0017)**2)*ss(.056,.030,az)*(x>.02)*(.9-.12*k)
for k in(-2,-1,0,1,2):
    dy=y_-.004-k*.0055*(1+(az-.050)*28);ln+=.8*np.exp(-(dy/.0009)**2)*ss(.049,.054,az)*ss(.069,.060,az)*(np.abs(y_)<.022)
xx=np.clip((ny+.004-y_)/(ny+.004-(mouth[1]-.012)),0,1);path=.0165+.013*xx**.9;ln+=1.5*np.exp(-((az-path)/.0021)**2)*ss(ny+.008,ny-.004,y_)*ss(mouth[1]-.022,mouth[1]-.006,y_)
for k in range(2):ln+=.55*np.exp(-((y_+.0165+.006*k-((az-.032)*7)**2*.12)/.0010)**2)*ss(.017,.022,az)*ss(.049,.041,az)*(x>.03)
for k in(-1,1):ln+=.8*np.exp(-((z_-k*.0052)/.0012)**2)*ss(.012,.018,y_)*ss(.034,.026,y_)*(x>.05)
for k,yy in enumerate((-.128,-.142,-.156)):ln+=.7*np.exp(-((y_-yy-wob(38+7*k,.0016))/.0014)**2)*(x>-.02)
ln=np.clip(ln*(.75+.25*gaussian_filter(rng.standard_normal((S,S)),6)*12),0,1.3)/1.3
A=np.stack([lip,np.clip(flush,0,1),np.clip(beard,0,1),ln],-1);A[~hit]=0
tex('face',A,1.3)
BR=np.zeros((S,S,4));b0=zero(0)[0]
for k,nme in enumerate(('eyebrow001','eyebrow009','eyebrow010')):
    q=mh.Clo(mh.R+f'/pack/eyebrows/{nme}/{nme}.mhclo');X=rig.G(q.fit(b0)*.1);X[:,1]-=b0[:13380,1].min()*.1;X=rig.skin(X,np.eye(len(rig.B))[np.full(len(X),BI['head'])],zero(0)[2]);U=huv(X)
    f,t=weld(q.F,q.FT);r,h_=raster(S,U,f,q.VT[t]);a=np.asarray(Image.open(mh.R+f'/pack/eyebrows/{nme}/{nme}.png').convert('RGBA'),float)[...,3]/255
    a=gaussian_filter(a,max(.5,a.shape[0]/900));yy=np.clip(((1-r[...,1])*a.shape[0]).astype(int),0,a.shape[0]-1);xx=np.clip((r[...,0]*a.shape[1]).astype(int),0,a.shape[1]-1);BR[...,k]=a[yy,xx]*h_
hl=np.where(x>.012,np.interp(az,[0,.028,.048,.060,.068,.076],[.066,.068,.058,.034,.004,-.006]),np.interp(x,[-.11,-.06,-.02,.012],[-.080,-.070,-.030,.0]))
grain=gaussian_filter(rng.standard_normal((S,S)),(5,1.2))*7;scalp=ss(-.004,.007,y_-hl+.0035*grain)*(1-ss(.079,.083,az)*ss(-.06,-.045,y_)*ss(.045,.03,y_))
BR[...,3]=scalp*hit
tex('brows',BR,1.6)
Image.fromarray((np.concatenate([A[...,:3],BR[...,:3]],1)[::-1]*255).astype(np.uint8)).save(mh.R+'/faces.png')
