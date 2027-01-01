/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
namespace mp {
using U=unsigned;using B=unsigned char;
inline U be16(const B*p){return (U)p[0]*256+p[1];}
inline U be32(const B*p){return (U)p[0]<<24|(U)p[1]<<16|(U)p[2]<<8|p[3];}
inline void copy(B*d,const B*s,U n){for(U i=0;i<n;++i)d[i]=s[i];}
struct Bits {
 B b[512]; U n=0,pos=0;bool ok=true;
 bool init(const B*p,U len){n=pos=0;ok=true;U zeros=0;for(U i=0;i<len;i++){if(zeros>=2&&p[i]==3){zeros=0;continue;}if(n==sizeof b)return false;b[n++]=p[i];zeros=p[i]==0?zeros+1:0;}return n>0;}
 U get(U k){if(k>31||pos+k>n*8){ok=false;return 0;}U v=0;while(k--){v=(v<<1)|((b[pos>>3]>>(7-(pos&7)))&1);++pos;}return v;}
 U ue(){U z=0;while(ok&&!get(1)){if(++z>24){ok=false;return 0;}}return ok?((1u<<z)-1+get(z)):0;}
 int se(){U x=ue();return x&1?(int)((x+1)/2):-(int)(x/2);}
};
struct Size {U w=0,h=0,cw=0,ch=0,x=0,y=0;};
inline bool sps(const B*p,U n,Size &s){
 if(n<5||(p[0]&31)!=7)return false;Bits b;if(!b.init(p+1,n-1))return false;
 U profile=b.get(8);b.get(8);b.get(8);b.ue();
 U chroma=1;
 if(profile==100||profile==110||profile==122||profile==244||profile==44||profile==83||profile==86||profile==118||profile==128||profile==138||profile==139||profile==134||profile==135){
  chroma=b.ue();if(chroma!=1)return false;if(b.ue()!=0||b.ue()!=0)return false;b.get(1);
  if(b.get(1))for(U i=0;i<8;i++)if(b.get(1)){int last=8,next=8;for(U j=0;j<(i<6?16u:64u);j++){if(next)next=(last+b.se()+256)&255;last=next?next:last;}}
 }
 if(chroma!=1)return false;
 b.ue();U poc=b.ue();if(poc==0)b.ue();else if(poc==1){b.get(1);b.se();b.se();U a=b.ue();if(a>256)return false;while(a--)b.se();}else if(poc>2)return false;
 b.ue();b.get(1);U mbw=b.ue()+1,mbh=b.ue()+1;U frame=b.get(1);if(!frame)return false;b.get(1);
 U l=0,r=0,t=0,d=0;if(b.get(1)){l=b.ue();r=b.ue();t=b.ue();d=b.ue();}
 if(!b.ok||mbw>256||mbh>256||l+r>mbw*8||t+d>mbh*8)return false;
 s.w=mbw*16;s.h=mbh*16;s.x=l*2;s.y=t*2;s.cw=s.w-2*(l+r);s.ch=s.h-2*(t+d);return s.cw>0&&s.ch>0;
}
// HEVC SPS (ISO/IEC 23008-2): parse dimensions without allocating picture buffers.
struct HevcInfo { U width=0,height=0,chroma=0,depth=0,profile=0,level=0; };
__attribute__((noinline)) inline bool hevcSps(const B*p,U n,HevcInfo &out){
 if(n<4||(p[0]&0x80)||((p[0]>>1)&63)!=33||!(p[1]&7))return false;
 Bits b;if(!b.init(p+2,n-2))return false;
 b.get(4);U layers=b.get(3);b.get(1);if(layers>6)return false;
 b.get(3);U profile=b.get(5);b.get(16);b.get(16);b.get(16);b.get(16);b.get(16);U level=b.get(8);
 U subProfile[7]={},subLevel[7]={};
 for(U i=0;i<layers;++i){subProfile[i]=b.get(1);subLevel[i]=b.get(1);}
 if(layers)for(U i=layers;i<8;++i)b.get(2);
 for(U i=0;i<layers;++i){if(subProfile[i]){b.get(8);for(U j=0;j<5;++j)b.get(16);}if(subLevel[i])b.get(8);}
 b.ue();U chroma=b.ue();if(chroma>3)return false;bool separate=chroma==3&&b.get(1);
 U w=b.ue(),h=b.ue(),l=0,r=0,t=0,d=0;
 if(b.get(1)){l=b.ue();r=b.ue();t=b.ue();d=b.ue();}
 U depth=b.ue(),chromaDepth=b.ue();
 if(!b.ok||!w||!h||w>8192||h>8192||depth>8||chromaDepth>8)return false;
 U sx=!separate&&(chroma==1||chroma==2)?2:1,sy=!separate&&chroma==1?2:1;
 if(l+r>=w/sx||t+d>=h/sy)return false;
 out={w-sx*(l+r),h-sy*(t+d),chroma,depth+8,profile,level};return true;
}
inline U start(const B*p,U n,U at,U &prefix){for(U i=at;i+3<=n;i++){if(!p[i]&&!p[i+1]){if(p[i+2]==1){prefix=3;return i;}if(i+3<n&&!p[i+2]&&p[i+3]==1){prefix=4;return i;}}}prefix=0;return n;}
inline bool findSps(const B*p,U n,Size &s){U k=0,pos=start(p,n,0,k);while(pos<n&&pos+k<n){U a=pos+k,nextK=0,next=start(p,n,a+1,nextK);if((p[a]&31)==7&&sps(p+a,next-a,s))return true;pos=next;k=nextK;}return false;}
inline bool hasNal(const B*p,U n,U type){U k=0,pos=start(p,n,0,k);while(pos<n&&pos+k<n){if((p[pos+k]&31)==type)return true;U a=pos+k;pos=start(p,n,a+1,k);}return false;}
// Count an IRAP only when a NAL begins a picture; collect SPS/VPS/PPS from Annex B.
struct HevcAccess { HevcInfo info; bool vps=false,sps=false,pps=false,irap=false; };
__attribute__((noinline)) inline HevcAccess inspectHevc(const B*p,U n){
 HevcAccess a;U k=0,pos=start(p,n,0,k);
 while(pos<n&&pos+k+2<n){
  U h=pos+k,nextK=0,next=start(p,n,h+2,nextK),type=(p[h]>>1)&63;
  if(next>=h+3&&!(p[h]&0x80)&&(p[h+1]&7)){
   if(type==32)a.vps=true;
   else if(type==33){HevcInfo i;if(hevcSps(p+h,next-h,i)){a.sps=true;a.info=i;}}
   else if(type==34)a.pps=true;
   else if(type>=16&&type<=21&&(p[h+2]&128))a.irap=true;
  }
  pos=next;k=nextK;
 }
 return a;
}
using Feed=void(*)(const B*,U,void*);
struct Rtp {
 static constexpr U cap=1024*1024;B data[cap];U n=0,stamp=0,seq=0;bool seen=false,fu=false,broken=false;U packets=0,drops=0;
 void reset(){n=stamp=seq=packets=drops=0;seen=fu=broken=false;}
 bool add(const B*p,U k){if(k>cap-n){broken=true;return false;}copy(data+n,p,k);n+=k;return true;}
 bool nal(const B*p,U k){const B sc[4]={0,0,0,1};return k&&add(sc,4)&&add(p,k);}
 void flush(Feed f,void *ctx){if(n&&!broken&&!fu)f(data,n,ctx);else if(n)++drops;n=0;fu=broken=false;}
 void packet(const B*p,U k,int pt,Feed f,void*ctx){
  if(k<12||(p[0]>>6)!=2||(p[1]&127)!=pt)return;U h=12+4*(p[0]&15);if(h>=k)return;
  if(p[0]&16){if(h+4>k)return;h+=4+4*be16(p+h+2);}U pad=(p[0]&32)?p[k-1]:0;if(h>=k||pad>=k-h)return;
  U t=be32(p+4),s=be16(p+2);bool gap=seen&&s!=((seq+1)&65535);
  if(seen&&t!=stamp){if(gap)broken=true;flush(f,ctx);}if(gap){broken=true;++drops;}seen=true;stamp=t;seq=s;++packets;
  p+=h;k-=h+pad;U type=p[0]&31;
  if(type>=1&&type<=23){if(fu)broken=true;nal(p,k);}
  else if(type==24){if(fu)broken=true;U a=1;while(a+2<=k){U len=be16(p+a);a+=2;if(!len||len>k-a){broken=true;break;}nal(p+a,len);a+=len;}if(a!=k)broken=true;}
  else if(type==28&&k>2){bool first=(p[1]&128)!=0,last=(p[1]&64)!=0;U nt=p[1]&31;if(!nt||nt>=24||(first&&last)){broken=true;}else if(first){if(fu)broken=true;B hdr=(p[0]&0xe0)|nt;nal(&hdr,1);fu=true;add(p+2,k-2);}else if(fu){add(p+2,k-2);if(last)fu=false;}else broken=true;}
  else broken=true;
  // Marker is in the original RTP header (p was advanced by h).
  if(p[-(int)h+1]&128)flush(f,ctx);
 }
};
struct Ts {
 B packetBuf[188];U have=0;int pmt=-1,pid=-1,codec=0,cc=-1;U packets=0,drops=0;bool pes=false;
 B data[1024*1024];U n=0;bool broken=false;
 void reset(){have=n=packets=drops=0;pmt=pid=cc=-1;codec=0;pes=broken=false;}
 void flush(Feed f,void *ctx){if(n&&!broken)f(data,n,ctx);else if(n)++drops;n=0;broken=false;}
 void section(const B*p,U k,int which){
  if(!k)return;U off=1+p[0];if(off+3>k)return;p+=off;k-=off;U len=3+((p[1]&15)<<8)+p[2];if(len>k||len<12)return;
  if(which==0&&p[0]==0){for(U i=8;i+4<=len-4;i+=4)if(be16(p+i)){pmt=((p[i+2]&31)<<8)|p[i+3];break;}}
  if(which==pmt&&p[0]==2&&len>=16){U i=12+((p[10]&15)<<8)+p[11];while(i+5<=len-4){U j=5+((p[i+3]&15)<<8)+p[i+4];if(j>len-4-i)break;if(p[i]==0x1b||p[i]==0x24){codec=p[i]==0x1b?1:2;pid=((p[i+1]&31)<<8)|p[i+2];break;}i+=j;}}
 }
 void pkt(const B*p,Feed f,void*ctx){
  ++packets;if(p[1]&128)return;
  int which=((p[1]&31)<<8)|p[2];bool first=p[1]&64;U mode=(p[3]>>4)&3,h=4;
  if(!(mode&1))return;if(mode&2){h+=1+p[4];if(h>=188)return;}
  const B *q=p+h;U k=188-h;
  if(first&&(which==0||which==pmt)){section(q,k,which);return;}if(which!=pid||(codec!=1&&codec!=2))return;
  int c=p[3]&15;if(cc>=0&&c!=((cc+1)&15)){broken=true;++drops;}cc=c;
  if(first){flush(f,ctx);pes=false;if(k<9||q[0]||q[1]||q[2]!=1||(q[3]&0xf0)!=0xe0)return;U skip=9+q[8];if(skip>k)return;q+=skip;k-=skip;pes=true;}
  if(pes){if(k>sizeof data-n){broken=true;return;}copy(data+n,q,k);n+=k;}
 }
 void input(const B*p,U k,Feed f,void*ctx){while(k--){B v=*p++;if(!have&&v!=0x47){++drops;continue;}packetBuf[have++]=v;if(have==188){pkt(packetBuf,f,ctx);have=0;}}}
};
}

