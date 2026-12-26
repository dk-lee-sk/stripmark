// Noise reduction on 16-bit linear RGB. Noise is measured from the photo itself (variance = a*signal + b),
// evened out with a square-root transform, then reduced with a 5-level wavelet: gently for detail, strongly for colour.
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <wasm_simd128.h>
typedef unsigned short u16; typedef v128_t V4;
#define LD(p) wasm_v128_load(p)
#define ST(p,v) wasm_v128_store(p,v)
static inline void mm(V4&a,V4&b){V4 t=wasm_f32x4_pmin(a,b);b=wasm_f32x4_pmax(a,b);a=t;}
// 3x3 median of a whole plane, four pixels at a time
static void median3(const float*p,float*q,int W,int H){memcpy(q,p,sizeof(float)*W*H);for(int y=1;y<H-1;y++){const float*c=p+y*W;for(int x=1;x<W-4;x+=4){V4 v[9]={LD(c+x-W-1),LD(c+x-W),LD(c+x-W+1),LD(c+x-1),LD(c+x),LD(c+x+1),LD(c+x+W-1),LD(c+x+W),LD(c+x+W+1)};
  mm(v[1],v[2]);mm(v[4],v[5]);mm(v[7],v[8]);mm(v[0],v[1]);mm(v[3],v[4]);mm(v[6],v[7]);mm(v[1],v[2]);mm(v[4],v[5]);mm(v[7],v[8]);mm(v[0],v[3]);mm(v[5],v[8]);mm(v[4],v[7]);mm(v[3],v[6]);mm(v[1],v[4]);mm(v[2],v[5]);mm(v[4],v[7]);mm(v[4],v[2]);mm(v[6],v[4]);mm(v[4],v[2]);ST(q+y*W+x,v[4]);}}}
// limit each pixel to the second-highest and second-lowest of its neighbours
static void despeck(const float*p,float*q,int W,int H){memcpy(q,p,sizeof(float)*W*H);for(int y=1;y<H-1;y++){const float*c=p+y*W;for(int x=1;x<W-4;x+=4){V4 n[8]={LD(c+x-W-1),LD(c+x-W),LD(c+x-W+1),LD(c+x-1),LD(c+x+1),LD(c+x+W-1),LD(c+x+W),LD(c+x+W+1)};V4 h1=n[0],h2=wasm_f32x4_splat(-1e9f),l1=n[0],l2=wasm_f32x4_splat(1e9f);
  for(int k=1;k<8;k++){V4 z=n[k],a=wasm_f32x4_pmax(h1,z),b=wasm_f32x4_pmin(h1,z);h1=a;h2=wasm_f32x4_pmax(h2,b);a=wasm_f32x4_pmin(l1,z);b=wasm_f32x4_pmax(l1,z);l1=a;l2=wasm_f32x4_pmin(l2,b);}ST(q+y*W+x,wasm_f32x4_pmax(l2,wasm_f32x4_pmin(h2,LD(c+x))));}}}
static void noise_model(const u16*s,int w,int h,int c,float&a,float&b){
  std::vector<std::vector<float>> B(24); int st=std::max(1,(int)std::sqrt((double)w*h/600000));
  for(int y=2;y<h-2;y+=st)for(int x=2;x<w-2;x+=st){auto P=[&](int X,int Y){return (float)s[(Y*w+X)*3+c];};
    float m=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)m+=P(x+i,y+j);m/=9; if(m>45000)continue;
    float d=(4*P(x,y)-2*(P(x-1,y)+P(x+1,y)+P(x,y-1)+P(x,y+1))+P(x-1,y-1)+P(x+1,y-1)+P(x-1,y+1)+P(x+1,y+1))/6.f;
    int k=std::min(23,(int)(std::log2(m+1)*1.5f)); B[k].push_back(std::fabs(d));}
  double sw=0,sx=0,sy=0,sxx=0,sxy=0;for(int k=0;k<24;k++){auto&v=B[k];if(v.size()<400)continue;size_t q=v.size()*3/10;std::nth_element(v.begin(),v.begin()+q,v.end());double sd=v[q]/0.385,x=std::pow(2.0,(k+.5)/1.5),var=sd*sd,W=1/(var*var+1);sw+=W;sx+=W*x;sy+=W*var;sxx+=W*x*x;sxy+=W*x*var;}
  double D=sw*sxx-sx*sx; a=D>0?(sw*sxy-sx*sy)/D:0; b=sw>0?(sy-a*sx)/sw:1; if(a<.02f)a=.02f; if(b<1)b=1;}
static inline int R_(int i,int n){return i<0?-i:i>=n?2*n-2-i:i;}
static void smooth5(const float*in,float*out,float*tmp,int w,int h,int s){ // a-trous B3 spline
  const V4 k0=wasm_f32x4_splat(.375f),k1=wasm_f32x4_splat(.25f),k2=wasm_f32x4_splat(.0625f);
  #define MIX(c,b,d,a,e) wasm_f32x4_add(wasm_f32x4_mul(k0,c),wasm_f32x4_add(wasm_f32x4_mul(k1,wasm_f32x4_add(b,d)),wasm_f32x4_mul(k2,wasm_f32x4_add(a,e))))
  for(int y=0;y<h;y++){const float*p=in+y*w;float*q=tmp+y*w;auto edge=[&](int x){q[x]=.375f*p[x]+.25f*(p[R_(x-s,w)]+p[R_(x+s,w)])+.0625f*(p[R_(x-2*s,w)]+p[R_(x+2*s,w)]);};int x=0;for(;x<2*s&&x<w;x++)edge(x);for(;x+4<=w-2*s;x+=4)ST(q+x,MIX(LD(p+x),LD(p+x-s),LD(p+x+s),LD(p+x-2*s),LD(p+x+2*s)));for(;x<w;x++)edge(x);}
  for(int y=0;y<h;y++){const float*a=tmp+R_(y-2*s,h)*w,*b=tmp+R_(y-s,h)*w,*c=tmp+y*w,*d=tmp+R_(y+s,h)*w,*e=tmp+R_(y+2*s,h)*w;float*q=out+y*w;int x=0;for(;x+4<=w;x+=4)ST(q+x,MIX(LD(c+x),LD(b+x),LD(d+x),LD(a+x),LD(e+x)));for(;x<w;x++)q[x]=.375f*c[x]+.25f*(b[x]+d[x])+.0625f*(a[x]+e[x]);}}
static float denoise16(u16*img,int w,int h,float ky,float kc){
  float a[3],b[3];for(int c=0;c<3;c++)noise_model(img,w,h,c,a[c],b[c]);
  float level=std::sqrt(a[1]*8000+b[1])/8000; // noise as a share of a mid tone
  if(level<.012f)ky*=.7f; // clean photos: leave fine texture alone
  if(level>.04f)ky*=1.25f;
  const int M=68,T=512;std::vector<u16> out((size_t)w*h*3);const int N=T+2*M;std::vector<float> P[3],lo(N*N),tmp(N*N),acc(N*N);for(auto&v:P)v.resize(N*N);
  // expected noise per level after demosaicing (neighbouring pixels are related, so coarse levels hold more than white noise would)
  const float SY[5]={.72f,.36f,.19f,.105f,.06f},SC[5]={.80f,.62f,.42f,.27f,.17f};
  for(int ty=0;ty<h;ty+=T)for(int tx=0;tx<w;tx+=T){int x0=std::max(0,tx-M),y0=std::max(0,ty-M),x1=std::min(w,tx+T+M),y1=std::min(h,ty+T+M),W=x1-x0,H=y1-y0;if(W<40||H<40){for(int y=ty;y<std::min(h,ty+T);y++)memcpy(&out[((size_t)y*w+tx)*3],&img[((size_t)y*w+tx)*3],(std::min(w,tx+T)-tx)*6);continue;}
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){const u16*s=img+((size_t)(y+y0)*w+x+x0)*3;float v[3];for(int c=0;c<3;c++)v[c]=2/a[c]*std::sqrt(a[c]*s[c]+.375f*a[c]*a[c]+b[c]);int i=y*W+x;P[0][i]=(v[0]+2*v[1]+v[2])*.25f;P[1][i]=v[0]-v[1];P[2][i]=v[2]-v[1];}
    if(level>=.012f){memcpy(tmp.data(),P[0].data(),sizeof(float)*W*H);despeck(tmp.data(),P[0].data(),W,H);if(level>.03f){despeck(P[0].data(),tmp.data(),W,H);if(level>.05f)median3(tmp.data(),P[0].data(),W,H);else memcpy(P[0].data(),tmp.data(),sizeof(float)*W*H);}for(int c=1;c<3;c++){median3(P[c].data(),tmp.data(),W,H);median3(tmp.data(),P[c].data(),W,H);}}
    for(int c=0;c<3;c++){float*cur=P[c].data();std::fill(acc.begin(),acc.begin()+W*H,0.f);
      for(int l=0;l<(level<.012f?3:5);l++){int s=1<<l;if(4*s>=std::min(W,H))break;smooth5(cur,lo.data(),tmp.data(),W,H,s);float t=c?kc*(level<.012f?1.25f:l==0?1.1f:1.1f+std::min(.9f,level*18))*SC[l]:ky*.62f*SY[l];
        {const V4 T2=wasm_f32x4_splat(t*t);int i=0;for(;i+4<=W*H;i+=4){V4 L=LD(&lo[i]),d=wasm_f32x4_sub(LD(cur+i),L),dd=wasm_f32x4_mul(d,d),g=wasm_f32x4_gt(dd,T2),z=wasm_f32x4_sub(d,wasm_f32x4_div(wasm_f32x4_mul(T2,d),dd));ST(&acc[i],wasm_f32x4_add(LD(&acc[i]),wasm_v128_and(z,g)));ST(cur+i,L);}for(;i<W*H;i++){float d=cur[i]-lo[i],m=d*d/(t*t+1e-9f);acc[i]+=m>1?d*(1-1/m):0;cur[i]=lo[i];}}} // garrote shrink keeps edges
      for(int i=0;i<W*H;i++)cur[i]+=acc[i];
      if(level>.03f){for(int k=0;k<(level>.05f?3:1);k++){despeck(cur,tmp.data(),W,H);memcpy(cur,tmp.data(),sizeof(float)*W*H);}}} // specks strong enough to pass as detail
    for(int y=ty-y0;y<std::min(h,ty+T)-y0;y++)for(int x=tx-x0;x<std::min(w,tx+T)-x0;x++){int i=y*W+x;float g=P[0][i]-(P[1][i]+P[2][i])*.25f,v[3]={g+P[1][i],g,g+P[2][i]};const u16*s=img+((size_t)(y+y0)*w+x+x0)*3;u16*o=&out[((size_t)(y+y0)*w+x+x0)*3];
      for(int c=0;c<3;c++){float q=v[c]>0?v[c]:0;q=q*q*a[c]*.25f-.125f*a[c]-b[c]/a[c];if(s[c]>=64000)q=s[c];o[c]=q<0?0:q>65535?65535:(u16)(q+.5f);}}}
  // smoothing makes deep shadows slightly too dark; put their average brightness back
  for(int c=0;c<3;c++){const int K=64;double si[K]={0},so[K]={0};long n[K]={0};size_t N3=(size_t)w*h*3;for(size_t i=c;i<N3;i+=3){int k=std::min(K-1,(int)(std::sqrt((float)out[i])*.8f));si[k]+=img[i];so[k]+=out[i];n[k]++;}
    float d[K+1];for(int k=0;k<K;k++)d[k]=n[k]>2000?(float)((si[k]-so[k])/n[k]):0;d[K-1]=d[K]=0;for(int k=1;k<K-1;k++)d[k]=(d[k-1]+2*d[k]+d[k+1])*.25f;for(int k=K-12;k<K;k++)d[k]*=(K-1-k)/12.f;
    for(size_t i=c;i<N3;i+=3){float u=std::sqrt((float)out[i])*.8f-.5f;if(u<K-2){int k=u<0?0:(int)u;float t=u<0?0:u-k,v=out[i]+d[k]+(d[k+1]-d[k])*t;out[i]=v<0?0:v>65535?65535:(u16)(v+.5f);}}}
  memcpy(img,out.data(),out.size()*2);return level;}
