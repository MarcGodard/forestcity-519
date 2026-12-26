import sys,os;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import mh,glob,numpy as np
def comps(n,F):
    p=list(range(n))
    def f(a):
        while p[a]!=a:p[a]=p[p[a]];a=p[a]
        return a
    for q in F:
        r=f(q[0])
        for b in q[1:]:p[f(b)]=r
    return np.array([f(i) for i in range(n)])
if __name__=='__main__':
    for p in sorted(glob.glob(mh.R+'/pack/clothes/*/*.mhclo')):
        q=mh.Clo(p);c=comps(len(q.V),q.F);X=q.fit(mh.shape(mh.macro('female' in p,.2,.5,.5,{'caucasian':1})));print(os.path.basename(p))
        for r in np.unique(c):
            m=c==r;n=sum(1 for f in q.F if c[f[0]]==r);k=np.flatnonzero(m)
            u=q.VT[sorted({t for f,g in zip(q.F,q.FT) if c[f[0]]==r for t in g})]
            if n>30:print('   root',r,'v',m.sum(),'f',n,'lo',X[m].min(0).round(1),'hi',X[m].max(0).round(1),'uv',u.min(0).round(2),u.max(0).round(2))
