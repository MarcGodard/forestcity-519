import sys,os,json;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import mh,numpy as np
s=json.load(open(mh.R+'/data/rigs/default.mhskel'))
def J(V,b,e='head'): return V[s['joints'][s['bones'][b][e]]].mean(0)
if __name__=='__main__':
  C={'caucasian':1}
  for n,m in {'m':(0,.2,.5,.5,C),'f':(1,.2,.5,.5,C),'mold':(0,1,.5,.5,C),'fheavy':(1,.3,.4,1,C),'masian':(0,.2,.5,.5,{'asian':1}),'mafr':(0,.2,.5,.5,{'african':1})}.items():
    V=mh.shape(mh.macro(*m))*.1;b=V[:13380]
    print(n,'H %.3f'%(b[:,1].max()-b[:,1].min()),end=' ');f=b[:,1].min()
    P={k:J(V,k) for k in ['upperleg01.L','lowerleg01.L','foot.L','upperarm01.L','lowerarm01.L','wrist.L','neck01','head','spine05','spine01','spine03','eye.L','toe1-1.L','clavicle.L','finger3-1.L']}
    d=lambda a,b:np.linalg.norm(P[a]-P[b])
    print('hip y %.3f half %.3f knee y %.3f ankle %.3f thigh %.3f shin %.3f uarm %.3f farm %.3f shx %.3f shy %.3f neck %.3f head %.3f eye %.3f'%(P['upperleg01.L'][1]-f,P['upperleg01.L'][0],P['lowerleg01.L'][1]-f,P['foot.L'][1]-f,d('upperleg01.L','lowerleg01.L'),d('lowerleg01.L','foot.L'),d('upperarm01.L','lowerarm01.L'),d('lowerarm01.L','wrist.L'),P['upperarm01.L'][0],P['upperarm01.L'][1]-f,P['neck01'][1]-f,P['head'][1]-f,P['eye.L'][1]-f))
    print('   z:',{k:round(v[2],3) for k,v in P.items()}, 'chin..top', )
