// Thins a mesh by moving corners onto their neighbours, so every coarser level uses corners of the finer one. Seams of the uv and borders keep their line.
#include <cstdint>
#include <cmath>
#include <cstring>
#include <queue>
#include <set>
#include <vector>
#include <algorithm>
struct Q{double a[10]={};void add(double x,double y,double z,double d,double w){double v[4]={x,y,z,d};int k=0;for(int i=0;i<4;i++)for(int j=i;j<4;j++)a[k++]+=w*v[i]*v[j];}
 double at(const double*p)const{double v[4]={p[0],p[1],p[2],1},s=0;int k=0;for(int i=0;i<4;i++)for(int j=i;j<4;j++)s+=(i==j?1:2)*a[k++]*v[i]*v[j];return s;}
 void operator+=(const Q&o){for(int i=0;i<10;i++)a[i]+=o.a[i];}};
// P np*3, Fp/Ft nf*3 corners, imp np importance; want: number of targets, falling; out: for each target the count and its triangles
extern "C" int thin(int np,const double*P,const double*imp,int nf,int*Fp,int*Ft,int nw,const int*want,int*cnt,int*outP,int*outT){
 std::vector<std::vector<int>> vf(np);std::vector<char> dead(nf);std::vector<Q> q(np);std::vector<int> ver(np);
 auto nrm=[&](const int*f,double*n){const double*a=P+f[0]*3,*b=P+f[1]*3,*c=P+f[2]*3;double u[3],v[3];for(int k=0;k<3;k++)u[k]=b[k]-a[k],v[k]=c[k]-a[k];n[0]=u[1]*v[2]-u[2]*v[1];n[1]=u[2]*v[0]-u[0]*v[2];n[2]=u[0]*v[1]-u[1]*v[0];double l=sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(l>1e-15)for(int k=0;k<3;k++)n[k]/=l;return l*.5;};
 int live=0;for(int f=0;f<nf;f++){int*t=Fp+f*3;if(t[0]==t[1]||t[1]==t[2]||t[0]==t[2]){dead[f]=1;continue;}live++;for(int k=0;k<3;k++)vf[t[k]].push_back(f);}
 // of the edge a-b: faces on it, and whether the uv is torn there
 auto edge=[&](int a,int b,int*fs){int n=0;for(int f:vf[a])if(!dead[f]){int*t=Fp+f*3;if(t[0]==b||t[1]==b||t[2]==b){if(n<4)fs[n]=f;n++;}}return n;};
 auto tof=[&](int f,int v){for(int k=0;k<3;k++)if(Fp[f*3+k]==v)return Ft[f*3+k];return -1;};
 auto seam=[&](int a,int b){int fs[4];int n=edge(a,b,fs);if(n!=2)return true;return tof(fs[0],a)!=tof(fs[1],a)||tof(fs[0],b)!=tof(fs[1],b);};
 for(int f=0;f<nf;f++)if(!dead[f]){double n[3];int*t=Fp+f*3;double A=nrm(t,n);const double*p=P+t[0]*3;double d=-(n[0]*p[0]+n[1]*p[1]+n[2]*p[2]);for(int k=0;k<3;k++)q[t[k]].add(n[0],n[1],n[2],d,A);
  for(int k=0;k<3;k++){int a=t[k],b=t[(k+1)%3];if(seam(a,b)){const double*pa=P+a*3,*pb=P+b*3;double e[3]={pb[0]-pa[0],pb[1]-pa[1],pb[2]-pa[2]};double m[3]={e[1]*n[2]-e[2]*n[1],e[2]*n[0]-e[0]*n[2],e[0]*n[1]-e[1]*n[0]};double l=sqrt(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]);if(l>1e-12){for(double&x:m)x/=l;double dd=-(m[0]*pa[0]+m[1]*pa[1]+m[2]*pa[2]);q[a].add(m[0],m[1],m[2],dd,l*l*2);q[b].add(m[0],m[1],m[2],dd,l*l*2);}}}}
 struct E{double c;int v,u,s;bool operator<(const E&o)const{return c>o.c;}};std::priority_queue<E> h;
 auto push=[&](int v){std::set<int> nb;for(int f:vf[v])if(!dead[f])for(int k=0;k<3;k++)if(Fp[f*3+k]!=v)nb.insert(Fp[f*3+k]);for(int u:nb){double d=0;for(int k=0;k<3;k++)d+=(P[v*3+k]-P[u*3+k])*(P[v*3+k]-P[u*3+k]);h.push({(q[v].at(P+u*3)+1e-7*d)*imp[v],v,u,ver[v]});}};
 for(int v=0;v<np;v++)push(v);
 int wi=0,op=0;auto emit=[&]{int n=0;for(int f=0;f<nf;f++)if(!dead[f]){for(int k=0;k<3;k++)outP[op*3+k]=Fp[f*3+k],outT[op*3+k]=Ft[f*3+k];op++;n++;}cnt[wi++]=n;};
 while(wi<nw&&live<=want[wi])emit();
 while(wi<nw&&!h.empty()){E e=h.top();h.pop();if(e.s!=ver[e.v])continue;int v=e.v,u=e.u;int fs[4];int ne=edge(v,u,fs);if(ne<1||ne>2)continue;
  bool sv=false,bad=false;std::set<int> nv,nu;std::vector<int> ts;for(int f:vf[v])if(!dead[f]){for(int k=0;k<3;k++)if(Fp[f*3+k]!=v)nv.insert(Fp[f*3+k]);int t=tof(f,v);if(std::find(ts.begin(),ts.end(),t)==ts.end())ts.push_back(t);}
  bool border=false;for(int w:nv){int x[4];if(edge(v,w,x)==1)border=true;}sv=ts.size()>1;
  if(border&&ne!=1)continue;if(sv&&!seam(v,u))continue;if(ts.size()>2)continue;
  for(int f:vf[u])if(!dead[f])for(int k=0;k<3;k++)if(Fp[f*3+k]!=u)nu.insert(Fp[f*3+k]);int com=0;for(int w:nv)com+=nu.count(w);if(com!=ne)continue;
  int to[2]={-1,-1};for(size_t i=0;i<ts.size();i++){for(int j=0;j<ne;j++)if(tof(fs[j],v)==ts[i])to[i]=tof(fs[j],u);if(to[i]<0)bad=true;}if(bad)continue;
  for(int f:vf[v])if(!dead[f]){int t[3];memcpy(t,Fp+f*3,12);if(t[0]==u||t[1]==u||t[2]==u)continue;double a[3],b[3];nrm(t,a);for(int&x:t)if(x==v)x=u;double A=nrm(t,b);if(A<1e-12||a[0]*b[0]+a[1]*b[1]+a[2]*b[2]<.25){bad=true;break;}}
  if(bad)continue;
  for(int f:vf[v])if(!dead[f]){int*t=Fp+f*3;if(t[0]==u||t[1]==u||t[2]==u){dead[f]=1;live--;continue;}for(int k=0;k<3;k++)if(t[k]==v){t[k]=u;Ft[f*3+k]=to[Ft[f*3+k]==ts[0]?0:1];}vf[u].push_back(f);}
  vf[v].clear();ver[v]++;q[u]+=q[v];ver[u]++;push(u);std::set<int> nn;for(int f:vf[u])if(!dead[f])for(int k=0;k<3;k++)nn.insert(Fp[f*3+k]);for(int w:nn)if(w!=u)ver[w]++,push(w);
  while(wi<nw&&live<=want[wi])emit();}
 while(wi<nw)emit();return op;}
