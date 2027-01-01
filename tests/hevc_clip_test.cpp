#include <cstdio>
#include "../src/hevc_clip.h"
static mp::Ts ts;
static hc::Clip clip;
static void capture(const mp::B*p,mp::U n,void*){if(ts.codec==2)clip.add(p,n);}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 FILE *f=std::fopen(argv[1],"rb");if(!f)return 2;
 ts.reset();clip.reset();unsigned char buf[4093];size_t n;
 while(!clip.done&&(n=std::fread(buf,1,sizeof buf,f)))ts.input(buf,(mp::U)n,capture,0);
 if(!clip.done)ts.flush(capture,0);
 std::fclose(f);if(!clip.finish())return 1;
 std::fprintf(stderr,"MP4 HEVC preview: %u frames, %u bytes, %ux%u\n",clip.count,clip.pos,clip.info.width,clip.info.height);
 return std::fwrite(clip.data,1,clip.pos,stdout)==clip.pos?0:3;
}
