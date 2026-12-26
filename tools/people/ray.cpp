// How open every point is to the sky around it: 0 closed .. 1 open. Rays against triangles, over a grid of columns.
#include <cmath>
#include <vector>
#include <algorithm>
#include <thread>
extern "C" void open_(int n,const double*P,const double*N,int nt,const double*T,int rays,double reach,double*out){
 const double S=.02;double lo[3]={1e9,1e9,1e9},hi[3]={-1e9,-1e9,-1e9};for(int i=0;i<nt*3;i++)for(int k=0;k<3;k++)lo[k]=std::min(lo[k],T[i*3+k]),hi[k]=std::max(hi[k],T[i*3+k]);
 int D[3];for(int k=0;k<3;k++)D[k]=(int)((hi[k]-lo[k])/S)+1;std::vector<std::vector<int>> g((size_t)D[0]*D[1]*D[2]);
 for(int t=0;t<nt;t++){int a[3],b[3];for(int k=0;k<3;k++){double x=1e9,y=-1e9;for(int c=0;c<3;c++)x=std::min(x,T[t*9+c*3+k]),y=std::max(y,T[t*9+c*3+k]);a[k]=(int)((x-lo[k])/S);b[k]=std::min(D[k]-1,(int)((y-lo[k])/S));}for(int x=a[0];x<=b[0];x++)for(int y=a[1];y<=b[1];y++)for(int z=a[2];z<=b[2];z++)g[(size_t)(x*D[1]+y)*D[2]+z].push_back(t);}
 auto work=[&](int from,int to){for(int i=from;i<to;i++){const double*p=P+i*3,*n=N+i*3;double sum=0,all=0;for(int r=0;r<rays;r++){double u=(r+.5)/rays,ph=r*2.39996323,z=1-2*u,s=sqrt(1-z*z),d[3]={s*cos(ph),z,s*sin(ph)};double c=d[0]*n[0]+d[1]*n[1]+d[2]*n[2];if(c<.05)continue;all+=c;bool hit=false;
   for(double t=.0;t<reach&&!hit;t+=S*.5){int c3[3];bool in=true;for(int k=0;k<3;k++){double q=p[k]+n[k]*.0012+d[k]*t;c3[k]=(int)floor((q-lo[k])/S);if(c3[k]<0||c3[k]>=D[k])in=false;}if(!in)continue;
    for(int f:g[(size_t)(c3[0]*D[1]+c3[1])*D[2]+c3[2]]){const double*a=T+f*9;double e1[3],e2[3],h[3],q[3],o[3];for(int k=0;k<3;k++)e1[k]=a[3+k]-a[k],e2[k]=a[6+k]-a[k],o[k]=p[k]+n[k]*.0012-a[k];h[0]=d[1]*e2[2]-d[2]*e2[1];h[1]=d[2]*e2[0]-d[0]*e2[2];h[2]=d[0]*e2[1]-d[1]*e2[0];double det=e1[0]*h[0]+e1[1]*h[1]+e1[2]*h[2];if(fabs(det)<1e-14)continue;double U=(o[0]*h[0]+o[1]*h[1]+o[2]*h[2])/det;if(U<0||U>1)continue;q[0]=o[1]*e1[2]-o[2]*e1[1];q[1]=o[2]*e1[0]-o[0]*e1[2];q[2]=o[0]*e1[1]-o[1]*e1[0];double V=(d[0]*q[0]+d[1]*q[1]+d[2]*q[2])/det;if(V<0||U+V>1)continue;double w=(e2[0]*q[0]+e2[1]*q[1]+e2[2]*q[2])/det;if(w>1e-5&&w<reach){hit=true;break;}}}
   if(!hit)sum+=c;}out[i]=all>0?sum/all:1;}};
 std::vector<std::thread> th;int k=4;for(int i=0;i<k;i++)th.emplace_back(work,(int)((long)n*i/k),(int)((long)n*(i+1)/k));for(auto&t:th)t.join();}
