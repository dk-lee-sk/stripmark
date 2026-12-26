// Small wrapper around LibRaw for Stripmark: decode a raw file to 16-bit linear sRGB
#include <emscripten.h>
#include "libraw/libraw.h"
#include "denoise.h"
static LibRaw *R=nullptr; static libraw_processed_image_t *I=nullptr; static int out[20];
extern "C" {
EMSCRIPTEN_KEEPALIVE void raw_free(){ if(I){LibRaw::dcraw_clear_mem(I);I=nullptr;} if(R){R->recycle();delete R;R=nullptr;} }
EMSCRIPTEN_KEEPALIVE int raw_decode(void*buf,int len,int half,float ky,float kc){
  raw_free(); R=new LibRaw(); auto&p=R->imgdata.params;
  p.output_bps=16; p.output_color=1; p.gamm[0]=p.gamm[1]=1; p.no_auto_bright=1; p.use_camera_wb=1; p.use_auto_wb=0; p.user_flip=0; p.highlight=2; p.half_size=half; p.user_qual=3;
  int e=R->open_buffer(buf,len); if(e) return e;
  out[15]=R->imgdata.sizes.width; out[16]=R->imgdata.sizes.height; if(R->imgdata.idata.filters==9) p.user_qual=2; // Fujifilm X-Trans: one pass, three times faster
  e=R->unpack(); if(e) return e;
  e=R->dcraw_process(); if(e) return e;
  I=R->dcraw_make_mem_image(&e); if(!I) return e?e:-1;
  auto&s=R->imgdata.sizes; auto&c=s.raw_inset_crops[0];
  out[0]=I->width; out[1]=I->height; out[2]=I->colors; out[3]=I->bits; out[4]=(int)(size_t)I->data;
  out[5]=c.cleft; out[6]=c.ctop; out[7]=c.cwidth; out[8]=c.cheight; out[9]=s.left_margin; out[10]=s.top_margin; out[11]=s.width; out[12]=s.height;
  {auto*m=R->imgdata.color.pre_mul;float g=m[3]>0?m[3]:m[1],lo=std::min(std::min(m[0],m[1]),std::min(m[2],g)),hi=std::max(std::max(m[0],m[1]),std::max(m[2],g));out[14]=hi>0?(int)(65535*lo/hi):65535;}
  delete R; R=nullptr; out[13]=0; if(ky>0&&I->colors==3&&I->bits==16) out[13]=(int)(denoise16((u16*)I->data,I->width,I->height,half?ky*.38f:ky,half?kc*.55f:kc)*1e6f);
  return 0; }
// Straighten lens bending: copy rows y0..y0+n of a W x H picture out of the decoded image (Catmull-Rom).
// The picture sits at ox,oy with scale sx,sy; tx,ty,a,b,c describe the bend measured from the camera JPEG.
EMSCRIPTEN_KEEPALIVE void raw_warp(float ox,float oy,float sx,float sy,int W,int H,int y0,int n,float tx,float ty,float a,float b,float c,u16*o){
  const u16*d=(const u16*)I->data; const int iw=I->width,ih=I->height; const float R2=4.f/((float)W*W+(float)H*H);
  auto cw=[](float t,float*w){float t2=t*t,t3=t2*t;w[0]=.5f*(-t3+2*t2-t);w[1]=.5f*(3*t3-5*t2+2);w[2]=.5f*(-3*t3+4*t2+t);w[3]=.5f*(t3-t2);};
  for(int y=y0;y<y0+n;y++){ const float py=y+.5f-H*.5f; for(int x=0;x<W;x++,o+=3){ const float px=x+.5f-W*.5f,r=(px*px+py*py)*R2,f=1+a+r*(b+r*c);
    const float X=ox+(px*f+tx*W+W*.5f)*sx-.5f,Y=oy+(py*f+ty*W+H*.5f)*sy-.5f; const int ix=(int)floorf(X),iy=(int)floorf(Y); float wx[4],wy[4]; cw(X-ix,wx); cw(Y-iy,wy);
    float s[3]={0,0,0};
    if(ix>0&&iy>0&&ix+2<iw&&iy+2<ih){ const u16*q=d+((size_t)(iy-1)*iw+ix-1)*3; for(int j=0;j<4;j++,q+=iw*3) for(int e=0;e<3;e++) s[e]+=wy[j]*(wx[0]*q[e]+wx[1]*q[3+e]+wx[2]*q[6+e]+wx[3]*q[9+e]); }
    else for(int j=0;j<4;j++){ const int v=std::min(std::max(iy-1+j,0),ih-1); for(int i=0;i<4;i++){ const int u=std::min(std::max(ix-1+i,0),iw-1); const u16*q=d+((size_t)v*iw+u)*3; for(int e=0;e<3;e++) s[e]+=wy[j]*wx[i]*q[e]; } }
    for(int e=0;e<3;e++) o[e]=s[e]<=0?0:s[e]>=65535?65535:(u16)(s[e]+.5f); } } }
EMSCRIPTEN_KEEPALIVE int* raw_info(){return out;}
EMSCRIPTEN_KEEPALIVE const char* raw_err(int e){return LibRaw::strerror(e);}
}
