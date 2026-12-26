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
  e=R->unpack(); if(e) return e;
  e=R->dcraw_process(); if(e) return e;
  I=R->dcraw_make_mem_image(&e); if(!I) return e?e:-1;
  auto&s=R->imgdata.sizes; auto&c=s.raw_inset_crops[0];
  out[0]=I->width; out[1]=I->height; out[2]=I->colors; out[3]=I->bits; out[4]=(int)(size_t)I->data;
  out[5]=c.cleft; out[6]=c.ctop; out[7]=c.cwidth; out[8]=c.cheight; out[9]=s.left_margin; out[10]=s.top_margin; out[11]=s.width; out[12]=s.height;
  {auto*m=R->imgdata.color.pre_mul;float g=m[3]>0?m[3]:m[1],lo=std::min(std::min(m[0],m[1]),std::min(m[2],g)),hi=std::max(std::max(m[0],m[1]),std::max(m[2],g));out[14]=hi>0?(int)(65535*lo/hi):65535;}
  delete R; R=nullptr; out[13]=0; if(ky>0&&I->colors==3&&I->bits==16) out[13]=(int)(denoise16((u16*)I->data,I->width,I->height,half?ky*.38f:ky,half?kc*.55f:kc)*1e6f);
  return 0; }
EMSCRIPTEN_KEEPALIVE int* raw_info(){return out;}
EMSCRIPTEN_KEEPALIVE const char* raw_err(int e){return LibRaw::strerror(e);}
}
