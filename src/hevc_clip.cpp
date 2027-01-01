/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "hevc_clip.h"
namespace hc {
void Clip::put(U v,U n){if(n>capacity-pos){bad=true;return;}while(n){--n;data[pos++]=(B)(v>>(8*n));}}
void Clip::raw(const B*p,U n){if(n>capacity-pos){bad=true;return;}mp::copy(data+pos,p,n);pos+=n;}
void Clip::zeros(U n){while(n--)put(0,1);}
void Clip::tag(const char*s){for(U i=0;i<4;i++)put((B)s[i],1);}
void Clip::patch(U off,U v){if(off>pos||pos-off<4){bad=true;return;}for(U i=0;i<4;i++)data[off+i]=(B)(v>>(24-8*i));}
U Clip::box(const char*s){U at=pos;put(0,4);tag(s);return at;}
void Clip::end(U at){patch(at,pos-at);}
void Clip::full(U flags){put(flags,4);}
void Clip::matrix(){put(0x10000,4);zeros(12);put(0x10000,4);zeros(12);put(0x40000000,4);}
void Clip::reset(){pos=count=0;bad=done=false;info={};for(U i=0;i<3;i++)cfgN[i]=0;
  U f=box("ftyp");tag("isom");put(0x200,4);tag("isom");tag("iso6");tag("mp41");end(f);
  mdat=box("mdat");firstSample=pos;
 }
bool Clip::config(U i,const B*p,U n){
  if(!n||n>maxConfig)return false;
  if(count){if(cfgN[i]!=n)return false;for(U j=0;j<n;j++)if(cfg[i][j]!=p[j])return false;return true;}
  if(i==1){mp::HevcInfo v;if(!mp::hevcSps(p,n,v)||v.chroma!=1||v.depth!=8||v.profile!=1||v.width>3840||v.height>2160)return false;info=v;}
  mp::copy(cfg[i],p,n);cfgN[i]=n;return true;
 }
bool Clip::add(const B*p,U n){
  if(done||bad||count>=maxSamples)return false;
  U k=0,at=mp::start(p,n,0,k),begin=pos,firsts=0;bool irap=false,other=false,invalid=false;
  while(at<n&&at+k+2<n){
   U h=at+k,nk=0,next=mp::start(p,n,h+2,nk),len=next-h;
   while(len>3&&!p[h+len-1])--len;
   U type=(p[h]>>1)&63;
   if(len<3||(p[h]&0x80)||!(p[h+1]&7)||(p[h]&1)||(p[h+1]&0xf8)){invalid=true;break;}
   if(type>=32&&type<=34){if(!config(type-32,p+h,len)){invalid=true;break;}}
   else if(type<=31){
    if(type<16||type>21){other=true;}
    else{
     irap=true;if(p[h+2]&128)++firsts;
     if(len+4>capacity-reserve-pos){done=true;pos=begin;return false;}
     put(len,4);raw(p+h,len);
    }
   }
   at=next;k=nk;
  }
  if(invalid){pos=begin;if(count)done=true;else for(U i=0;i<3;i++)cfgN[i]=0;return false;}
  if(!irap||other||firsts!=1||!cfgN[0]||!cfgN[1]||!cfgN[2]){pos=begin;return false;}
  sizes[count++]=pos-begin;if(count==maxSamples)done=true;return true;
 }
bool Clip::finish(){
  if(!count||bad||!cfgN[0]||!cfgN[1]||!cfgN[2])return false;
  mp::Bits b;if(!b.init(cfg[1]+2,cfgN[1]-2)||b.n<13)return false;
  U duration=count*500;
  end(mdat);
  U moov=box("moov"),mvhd=box("mvhd");full();zeros(8);put(1000,4);put(duration,4);put(0x10000,4);put(0x100,2);zeros(10);matrix();zeros(24);put(2,4);end(mvhd);
  U trak=box("trak"),tkhd=box("tkhd");full(7);zeros(8);put(1,4);zeros(4);put(duration,4);zeros(16);matrix();put(info.width<<16,4);put(info.height<<16,4);end(tkhd);
  U mdia=box("mdia"),mdhd=box("mdhd");full();zeros(8);put(1000,4);put(duration,4);put(0x55c4,2);zeros(2);end(mdhd);
  U hdlr=box("hdlr");full();zeros(4);tag("vide");zeros(12);put(0,1);end(hdlr);
  U minf=box("minf"),vmhd=box("vmhd");full(1);zeros(8);end(vmhd);
  U dinf=box("dinf"),dref=box("dref");full();put(1,4);U url=box("url ");full(1);end(url);end(dref);end(dinf);
  U stbl=box("stbl"),stsd=box("stsd");full();put(1,4);
  U hvc1=box("hvc1");zeros(6);put(1,2);zeros(16);put(info.width,2);put(info.height,2);put(0x480000,4);put(0x480000,4);zeros(4);put(1,2);zeros(32);put(24,2);put(0xffff,2);
  U hvcc=box("hvcC");put(1,1);raw(b.b+1,12);put(0xf000,2);put(0xfc,1);put(0xfc|info.chroma,1);put(0xf8|(info.depth-8),1);put(0xf8|(info.depth-8),1);put(0,2);
  put((((b.b[0]>>1)&7)+1)*8+((b.b[0]&1)?4:0)+3,1);put(3,1);
  for(U i=0;i<3;i++){put(0x80+32+i,1);put(1,2);put(cfgN[i],2);raw(cfg[i],cfgN[i]);}
  end(hvcc);end(hvc1);end(stsd);
  U stts=box("stts");full();put(1,4);put(count,4);put(500,4);end(stts);
  U stsc=box("stsc");full();put(1,4);put(1,4);put(count,4);put(1,4);end(stsc);
  U stsz=box("stsz");full();put(0,4);put(count,4);for(U i=0;i<count;i++)put(sizes[i],4);end(stsz);
  U stco=box("stco");full();put(1,4);put(firstSample,4);end(stco);
  U stss=box("stss");full();put(count,4);for(U i=1;i<=count;i++)put(i,4);end(stss);
  end(stbl);end(minf);end(mdia);end(trak);end(moov);
  done=true;return !bad;
 }
}
