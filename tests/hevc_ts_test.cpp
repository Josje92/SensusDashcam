// Host regression: the same bounded TS parser as Sensus extracts the first
// complete HEVC random-access picture. Decode its output with desktop FFmpeg
// separately; this does not imply a Windows CE decoder is available.
#include <cstdio>
#include <cassert>
#include "../src/media_protocol.h"
static mp::Ts ts;
static bool found=false;
static void capture(const mp::B*p,mp::U n,void*){
 if(found)return;
 auto a=mp::inspectHevc(p,n);
 if(!a.irap||!a.vps||!a.sps||!a.pps)return;
 assert(ts.codec==2);
 assert(a.info.width&&a.info.height&&a.info.depth==8&&a.info.chroma==1);
 std::fprintf(stderr,"HEVC Main=%u, level=%u, %ux%u, %u bit, keyframe %u bytes\n",
    a.info.profile,a.info.level,a.info.width,a.info.height,a.info.depth,n);
 assert(std::fwrite(p,1,n,stdout)==n);
 found=true;
}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 FILE *f=std::fopen(argv[1],"rb");if(!f)return 2;
 ts.reset();unsigned char buf[4093];size_t n;
 while(!found&&(n=std::fread(buf,1,sizeof buf,f)))ts.input(buf,(mp::U)n,capture,0);
 if(!found)ts.flush(capture,0);
 std::fclose(f);return found?0:1;
}
