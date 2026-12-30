# Masks on the common face. Layers 2 to 5 carry skin colour and relief.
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
lip=ss(.085,.73,gaussian_filter(im[...,3],3.1))
ny=nose[1];nb=ny-.012   # under the nose
flush=.85*g3([.06,ny-.004,.043],[.05,.022,.022])+.75*g3([nose[0],ny,0],[.03,.014,.014])+.35*g3([.08,mouth[1]-.034,0],[.04,.014,.018])+.9*ss(.070,.080,az)*ss(-.05,-.035,y_)*ss(.035,.02,y_)+.35*g3([.075,.0,.032],[.03,.012,.018])+.2*g3([.06,.05,0],[.05,.02,.05])+.38*g3([.075,-.0165,.031],[.03,.0055,.013])
top=np.interp(az,[0,.012,.026,.040,.058,.068,.078],[nb+.002,nb,nb-.012,nb-.008,nb+.005,.012,.018])
# A few days of growth thin out at the cheekbone, under the chin and beside the ear.
side=ss(.026,.057,az)
jaw=ss(-.136,-.096,y_-.14*az)
temple=ss(.002,.037,x+.27*np.clip(-.047-y_,0,.058))
beard=ss(.009+.014*side,-.010-.013*side,y_-top)*jaw*temple
# Continue the narrow strip in front of the ear up to the short hair.
burn=ss(.008,.025,x)*ss(.053,.034,x)*ss(-.047,-.016,y_)*ss(.021,.006,y_)*ss(.050,.062,az)
beard=np.maximum(beard,burn)
beard*=1-ss(.14,.5,gaussian_filter(im[...,3],2.2))
beard*=1-.58*g3([.08,mouth[1]-.016,.0135],[.05,.006,.009])
beard=gaussian_filter(beard,1.45)
# lines that come with age: brow, crow's feet, from the nose to the mouth, under the eyes, the neck
rng=np.random.default_rng(5);ln=np.zeros((S,S))
wob=lambda k,a:a*np.sin(z_*k+k)+a*.6*np.sin(z_*k*2.3+1.7*k)
for k,yy in enumerate((.034,.042,.051,.060)):ln+=.62*np.exp(-((y_-yy-wob(60+9*k,.0010)-.0035*np.cos(z_*48))/.0017)**2)*ss(.056,.030,az)*(x>.02)*(.9-.12*k)
for k in(-2,-1,0,1):
    dy=y_+.002-k*(.0024+.38*(az-.050))-.0014*np.sin(118*az+k)
    ln+=.57*np.exp(-(dy/.0011)**2)*ss(.046,.051,az)*ss(.064,.053,az)*ss(.021,.013,abs(y_))*ss(.022,.044,x)
xx=np.clip((ny+.004-y_)/(ny+.004-(mouth[1]-.012)),0,1);path=.0165+.013*xx**.9;ln+=1.5*np.exp(-((az-path)/.0021)**2)*ss(ny+.008,ny-.004,y_)*ss(mouth[1]-.022,mouth[1]-.006,y_)
for k in range(2):ln+=.55*np.exp(-((y_+.0165+.006*k-((az-.032)*7)**2*.12)/.0010)**2)*ss(.017,.022,az)*ss(.049,.041,az)*(x>.03)
for k in(-1,1):ln+=.8*np.exp(-((z_-k*.0052)/.0012)**2)*ss(.012,.018,y_)*ss(.034,.026,y_)*(x>.05)
for k,yy in enumerate((-.128,-.142,-.156)):ln+=.45*np.exp(-((y_-yy-wob(38+7*k,.0019))/.0021)**2)*ss(-.02,.044,x)
ln=np.clip(ln*(.75+.25*gaussian_filter(rng.standard_normal((S,S)),6)*12),0,1.3)/1.3
A=np.stack([lip,np.clip(flush,0,1),np.clip(beard,0,1),ln],-1);A[~hit]=0
tex('face',A,1.3)
BR=np.zeros((S,S,4));b0=zero(0)[0]
for k,nme in enumerate(('eyebrow001','eyebrow009','eyebrow010')):
    q=mh.Clo(mh.R+f'/pack/eyebrows/{nme}/{nme}.mhclo');X=rig.G(q.fit(b0)*.1);X[:,1]-=b0[:13380,1].min()*.1;X=rig.skin(X,np.eye(len(rig.B))[np.full(len(X),BI['head'])],zero(0)[2]);U=huv(X)
    f,t=weld(q.F,q.FT);r,h_=raster(S,U,f,q.VT[t]);a=np.asarray(Image.open(mh.R+f'/pack/eyebrows/{nme}/{nme}.png').convert('RGBA'),float)[...,3]/255
    a=gaussian_filter(a,max(.5,a.shape[0]/900));yy=np.clip(((1-r[...,1])*a.shape[0]).astype(int),0,a.shape[0]-1);xx=np.clip((r[...,0]*a.shape[1]).astype(int),0,a.shape[1]-1);BR[...,k]=a[yy,xx]*h_
hl=np.where(x>.012,np.interp(az,[0,.028,.048,.060,.068,.076],[.066,.068,.058,.034,.004,-.006]),np.interp(x,[-.11,-.06,-.02,.012],[-.080,-.070,-.030,.0]))
grain=gaussian_filter(rng.standard_normal((S,S)),(5,1.2))*7
hl+=.003*np.sin(77*z_+.3)*ss(.061,.030,az)
scalp=ss(-.003,.008,y_-hl+.0021*grain)
# The ear projects in front of the sideburn on the cylindrical map.
rim=ss(.056,.071,az)*ss(-.064,-.049,y_)*ss(.012,.001,y_)*ss(.025,.009,x)
nap=ss(-.013,.013,y_+.0026*grain)*ss(.034,.010,x)*ss(-.045,-.024,x)
scalp=np.maximum(scalp,nap)*(1-rim)
BR[...,3]=scalp*hit
# Hair has a shadow beneath the individual strokes.
for k in range(3):
    br=BR[...,k]
    BR[...,k]=np.clip((.70 if k==1 else .94)*br+.28*gaussian_filter(br,3.),0,1)
tex('brows',BR,.85)
Image.fromarray((np.concatenate([A[...,:3],BR[...,:3]],1)[::-1]*255).astype(np.uint8)).save(mh.R+'/faces.png')

def complexion():
    # Reproject the CC0 MakeHuman maps before thinning changes the triangles.
    from scipy.ndimage import map_coordinates
    _,source=weld(Fh,skinUV)
    uv,seen=raster(S,UVh,Tw,BVT[source],np.hypot(Pm[HIX][:,0]-.028,Pm[HIX][:,2])[Fw])
    uv,seen=fill(uv,seen,6)
    coords=[(1-uv[...,1])*2048-.5,uv[...,0]*2048-.5]
    # The eyes and lips move. Leave the gap between the lids and the inside of the mouth alone.
    mask=ss(-.118,-.094,y_)*ss(.072,.050,y_)*ss(-.006,.028,x)*ss(.080,.058,az)
    mask*=1-ss(.007,.002,abs(y_+.005))*ss(.016,.008,abs(az-.030))
    mask*=1-.90*ss(.007,.001,abs(y_-mouth[1]))*ss(.030,.020,az)
    use=mask*seen
    ref=(az<.045)&(y_>.026)&(y_<.052)&(x>.035)&seen
    def sample(folder):
        path=glob.glob(mh.R+'/pack/skins/'+folder+'/*.png')[0]
        with Image.open(path) as img:
            pixels=np.asarray(img.convert('RGB'),np.float32)
        rgb=np.stack([map_coordinates(channel,coords,order=1,mode='nearest') for channel in pixels.transpose(2,0,1)],2)
        return np.clip(rgb/np.maximum(np.median(rgb[ref],axis=0),1),.42,1.32)
    maps=[]
    for age in ('middleage','old'):
        for sex in ('male','female'):
            def layer(race):return sample('_'.join((age,race,sex)))
            rgb=.62*layer('caucasian')+.23*layer('african')+.15*layer('asian')
            value=rgb@np.array([.28,.52,.2])
            pores=value-gaussian_filter(value,1.8)
            tone=value-gaussian_filter(value,13.)
            detail=pores*.85+tone*.55
            # Remove most of the light painted into the source. Retain local variations.
            hue=gaussian_filter(rgb-value[...,None],(5.8,5.8,0))
            colour=.52*hue+(.53*(value-1.)+.62*detail)[...,None]
            # Brow hairs have a map of their own.
            colour*=1-.62*g3([.076,.017,.032],[.032,.012,.026])[...,None]
            relief=pores*2.3+tone*1.02
            skin=np.clip(.5+use[...,None]*np.dstack([colour,relief]),0,1).astype(np.float32)
            maps.append(('skin'+str(len(maps)),skin,.73))
            print(age,sex,'ratio',np.percentile(value[use>.8],[1,20,50,90]).round(3))
    return maps

skinMaps=complexion()
