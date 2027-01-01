/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "native_decoder.h"
#include "hevc_clip.h"
namespace nm {
using mp::U;using mp::B;using cam::Span;
static volatile U running=0,netStage=0,netError=0,bytes=0,packets=0,drops=0,codec=0,units=0,httpCode=0,rtspCode=0,setupCode=0,playCode=0,hevcKeys=0,hevcDepth=0,hevcProfile=0;
static U sock=cam::none,started,used;static bool recorded;
static char path[cam::recordPathSize],request[720],buf[131072],session[100],setup[200],targets[3][200],base[200],track[200];static U targetCount,targetIndex;
static mp::Rtp rtp;static mp::Ts ts;
static hc::Clip clip;
static volatile U clipReady=0,clipFrames=0,clipBytes=0,clipIoError=0;
static bool clipOnDisk=false;
static void clipPath(wchar_t *w){wsprintfW(w,L"%sdashcam-preview-v19.tmp.mp4",g_dir);}
static void cleanupClip(){
 if(!clipOnDisk)return;
 wchar_t w[320];clipPath(w);
 if(DeleteFileW(w)||GetFileAttributesW(w)==~0u)clipOnDisk=false;
}
static void cleanupStale(){clipOnDisk=true;cleanupClip();}
static __attribute__((noinline)) bool saveClip(){
 if(nd::stopping()||!clip.finish())return false;
 wchar_t w[320];clipPath(w);
 cleanupClip();if(clipOnDisk){clipIoError=GetLastError();return false;}
 HANDLE h=CreateFileW(w,0x40000000u,0,0,2,0x80u,0);
 if(!h||h==INVALID_HANDLE_VALUE){clipIoError=GetLastError();return false;}
 clipOnDisk=true;DWORD put=0;
 bool ok=WriteFile(h,clip.data,clip.pos,&put,0)&&put==clip.pos;
 if(!ok)clipIoError=GetLastError();CloseHandle(h);
 if(!ok||nd::stopping()){cleanupClip();return false;}
 clipFrames=clip.count;clipBytes=clip.pos;
 __atomic_store_n(&clipReady,1,__ATOMIC_RELEASE);return true;
}
static B config[8192],combined[1024*1024+8192];static U configN;static bool haveSps,havePps,startedDecoder;static mp::Size dimensions;
static bool expired(){return nd::stopping()||GetTickCount()-started>=14500u;}
static void fail(U e){if(!netError)netError=e;}
static bool receive(){
 if(used==sizeof buf){fail(0xeeee0020);return false;}
 int n=cam::api.recv(sock,buf+used,sizeof buf-used,0);
 if(n>0){used+=(U)n;bytes+=(U)n;return true;}if(n==0){fail(0xeeee0021);return false;}
 U e=cam::fault();if(e==10035){nd::drain();Sleep(2);return true;}fail(e);return false;
}
static void consume(U n){if(n>used)n=used;for(U i=n;i<used;++i)buf[i-n]=buf[i];used-=n;}
static bool sendText(const char *p){U n=cam::strLength(p);while(n&&!expired()){int k=cam::api.send(sock,p,n,0);if(k>0){p+=k;n-=k;}else if(k<0&&cam::fault()==10035)Sleep(2);else{fail(cam::fault());return false;}}return n==0;}
static bool connect(U port){
 netStage=1;if(!cam::init()){fail(0xeeee0022);return false;}
 sock=cam::api.open(2,1,6);if(sock==cam::none){fail(cam::fault());return false;}
 U on=1;if(cam::api.control(sock,(long)0x8004667e,&on)){fail(cam::fault());return false;}
 cam::Address dst=cam::address(cam::mangoalIp,port);
 if(cam::api.connect(sock,dst.b,16)==0)return true;
 U e=cam::fault();if(e!=10035&&e!=10036&&e!=10037){fail(e);return false;}
 while(!expired()&&GetTickCount()-started<3500u){
  struct Set{U count,s[1];};Set good={1,{sock}},bad={1,{sock}};int tv[2]={0,0};int k=cam::api.select(0,0,&good,&bad,tv);
  if(k<0){fail(cam::fault());return false;}if(k){int x=0,l=4;if(cam::api.state(sock,0xffff,0x1007,&x,&l)||x||!good.count){fail(x?x:cam::fault());return false;}return true;}Sleep(3);
 }fail(10060);return false;
}
static void configNal(const B*p,U len){
 if(!len||len>sizeof config-4)return;U type=p[0]&31;
 if(type==7){mp::Size s;if(!mp::sps(p,len,s))return;if(startedDecoder&&(s.w!=dimensions.w||s.h!=dimensions.h)){fail(0xeeee0023);nd::stop();return;}dimensions=s;haveSps=true;configN=0;havePps=false;}
 else if(type==8){if(!haveSps)return;havePps=true;}else return;
 if(len+4>sizeof config-configN){haveSps=havePps=false;configN=0;return;}
 const B sc[4]={0,0,0,1};mp::copy(config+configN,sc,4);configN+=4;mp::copy(config+configN,p,len);configN+=len;
}
static void scanConfig(const B*p,U n){U k=0,pos=mp::start(p,n,0,k);while(pos<n&&pos+k<n){U a=pos+k,nextK=0,next=mp::start(p,n,a+1,nextK);configNal(p+a,next-a);pos=next;k=nextK;}}
static void au(const B*p,U n,void*){
 if(expired()||nd::error||netError)return;++units;
 if(recorded&&ts.codec==2){
  codec=2;mp::HevcAccess a=mp::inspectHevc(p,n);
  if(a.sps){nd::width=a.info.width;nd::height=a.info.height;hevcDepth=a.info.depth;hevcProfile=a.info.profile;}
  if(a.irap)++hevcKeys;
  // Build a bounded 2 fps clip from independent pictures, for local Qt playback.
  if(!clip.done)clip.add(p,n);
  return;
 }
 scanConfig(p,n);
 if(!startedDecoder){
  if(!haveSps||!havePps||!mp::hasNal(p,n,5))return;
  if(!nd::start(dimensions)){if(!nd::error&&!expired())nd::error=0xeeee0024;nd::stop();return;}
  startedDecoder=true;
 }
 if(n>sizeof combined-configN){fail(0xeeee0025);nd::stop();return;}
 // Repeat parameter sets on a key frame; do not prepend to dependent pictures.
 U prefix=mp::hasNal(p,n,5)?configN:0;
 if(prefix)mp::copy(combined,config,prefix);mp::copy(combined+prefix,p,n);
 if(!nd::feed(combined,prefix+n)&&!expired())nd::stop();
}
static int b64(B c){return c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:-1;}
static __attribute__((noinline)) void sdpConfig(Span s){
 // sprop-parameter-sets can carry SPS/PPS out of band.
 int at=cam::find(s,"sprop-parameter-sets=");if(at<0)return;s=cam::cut(s,(U)at+21);
 static B nal[4096];U val=0,bits=0,n=0;
 for(U i=0;i<=s.n;++i){B c=i<s.n?(B)s.p[i]:0;if(c==','||c==';'||c=='\r'||c=='\n'||c==' '||!c){if(n)configNal(nal,n);n=bits=val=0;if(c!=',')break;continue;}if(c=='=')continue;int x=b64(c);if(x<0||n==sizeof nal)return;val=(val<<6)|(U)x;bits+=6;if(bits>=8){bits-=8;nal[n++]=(B)(val>>bits);}}
}
static int readMessage(){
 while(!expired()){int len=cam::messageLength(buf,used,sizeof buf);if(len<0){fail(0xeeee0026);return -1;}if(len)return len;if(!receive())return -1;}return -1;
}
static bool rtspPacket(int pt){
 if(used<4)return false;
 U len=((U)(B)buf[2]<<8)|(B)buf[3];if(used<4+len)return false;
 if(buf[1]==0){rtp.packet((B*)buf+4,len,pt,au,0);packets=rtp.packets;drops=rtp.drops;}
 consume(4+len);return true;
}
static bool live(){
 netStage=2;
 if(!sendText("DESCRIBE rtsp://192.168.1.254:554/novatek/sub RTSP/1.0\r\nCSeq: 2\r\nAccept: application/sdp\r\n\r\n"))return false;
 int len=readMessage();if(len<0)return false;rtspCode=cam::status(buf,(U)len,true);if(rtspCode!=200)return false;
 Span msg={buf,(U)len},sdp=cam::bodyOf(msg);int c=0,pt=-1;if(!cam::videoTrack(sdp,track,sizeof track,c,pt)||c!=1){codec=c;fail(0xeeee0027);return false;}codec=1;sdpConfig(sdp);
 Span b=cam::header(msg,"Content-Base:");if(!b.p)b=cam::header(msg,"Content-Location:");
 if(b.p&&cam::cameraUri(b)){if(!cam::tokenCopy(b,base,sizeof base,true))return false;}else{const char *v="rtsp://192.168.1.254:554/novatek/sub";cam::tokenCopy({v,cam::strLength(v)},base,sizeof base,true);}
 if(!cam::resolveControl(base,{track,cam::strLength(track)},setup,sizeof setup))return false;
 targetCount=cam::playTargets(sdp,base,setup,targets);if(!targetCount)return false;consume((U)len);
 // Bounded validated URI and session values from the same camera.
 unsigned pos=0;auto add=[&](const char *v){while(*v&&pos<sizeof request-1)request[pos++]=*v++;request[pos]=0;};
 add("SETUP ");add(setup);add(" RTSP/1.0\r\nCSeq: 3\r\nTransport: RTP/AVP/TCP;unicast;interleaved=0-1\r\n\r\n");
 netStage=3;if(!sendText(request))return false;len=readMessage();if(len<0)return false;setupCode=cam::status(buf,(U)len,true);
 Span sm={buf,(U)len};Span tr=cam::header(sm,"Transport:");if(setupCode!=200||!cam::sessionId(sm,session,sizeof session)||!cam::contains(tr.p,tr.n,"interleaved=0-1"))return false;consume((U)len);
 for(targetIndex=0;targetIndex<targetCount&&!expired();++targetIndex){
  pos=0;add("PLAY ");add(targets[targetIndex]);add(" RTSP/1.0\r\nCSeq: ");char digit[2]={(char)('4'+targetIndex),0};add(digit);add("\r\nSession: ");add(session);add("\r\n\r\n");
  netStage=4;if(!sendText(request))return false;
  while(!expired()){
   if(used&&buf[0]=='$'){if(rtspPacket(pt)){if(packets)netStage=5;if(nd::error||netError)return false;continue;}}
   else if(used&&(buf[0]=='\r'||buf[0]=='\n')){consume(1);continue;}
   else if(used){int z=cam::messageLength(buf,used,sizeof buf);if(z<0){fail(0xeeee0026);return false;}if(z){playCode=cam::status(buf,(U)z,true);consume((U)z);break;}}
   if(!receive())return false;
  }
  if(playCode==200||packets)break;if(playCode!=404&&playCode!=459&&playCode!=460)return false;
 }
 if(playCode!=200&&!packets)return false;netStage=5;
 while(!expired()&&!netError&&!nd::error){if(used&&buf[0]=='$'){if(rtspPacket(pt)){nd::drain();continue;}}else if(used&&(buf[0]=='\r'||buf[0]=='\n')){consume(1);continue;}else if(used){int z=cam::messageLength(buf,used,sizeof buf);if(z<0){fail(0xeeee0026);return false;}if(z){consume((U)z);continue;}}if(!receive())break;}
 return true;
}
static bool recording(){
 netStage=2;U at=0;auto add=[&](const char*v){while(*v&&at<sizeof request-1)request[at++]=*v++;request[at]=0;};
 add("GET ");add(path);add(" HTTP/1.0\r\nHost: 192.168.1.254\r\nConnection: close\r\n\r\n");if(!sendText(request))return false;
 Span body={0,0};while(!expired()){body=cam::bodyOf({buf,used});if(body.p)break;if(used>8192){fail(0xeeee0028);return false;}if(!receive())return false;}
 if(!body.p)return false;httpCode=cam::status(buf,used,false);if(httpCode!=200&&httpCode!=206)return false;
 Span enc=cam::header({buf,(U)(body.p-buf)},"Transfer-Encoding:");if(enc.p&& !cam::starts(enc,"identity",true)){fail(0xeeee0029);return false;}
 consume((U)(body.p-buf));netStage=5;
 while(!expired()&&!nd::error&&!netError){
  if(used){ts.input((B*)buf,used,au,0);used=0;packets=ts.packets;drops=ts.drops;codec=ts.codec;nd::drain();}
  if(codec==2&&(clip.done||bytes>=8u*1024*1024||GetTickCount()-started>=6500u))break;
  if(!receive())break;
 }
 if(codec==2&&!nd::stopping()){
  if(clip.count&&saveClip())netError=0;
  else if(!netError)fail(clipIoError?0xeeee002d:0xeeee0027);
 }
 return true;
}
static DWORD work(void*){
 started=GetTickCount();used=0;session[0]=0;bool ok=connect(recorded?80:554);
 if(ok)ok=recorded?recording():live();
 if(!ok&&!nd::error&&!netError&&!expired())fail(0xeeee002a);
 // Best effort, even after cancel; never send camera state-changing commands.
 if(sock!=cam::none){if(!recorded&&session[0]&&targetCount){U at=0;auto add=[&](const char*v){while(*v&&at<sizeof request-1)request[at++]=*v++;request[at]=0;};add("TEARDOWN ");add(targets[targetIndex<targetCount?targetIndex:0]);add(" RTSP/1.0\r\nCSeq: 9\r\nSession: ");add(session);add("\r\n\r\n");cam::api.send(sock,request,at,0);}cam::api.close(sock);sock=cam::none;}
 if(cam::initialized){cam::api.cleanup();cam::initialized=false;}nd::close();
 __atomic_store_n(&running,0,__ATOMIC_RELEASE);return 0;
}
static bool busy(){return __atomic_load_n(&running,__ATOMIC_ACQUIRE)!=0;}
static bool start(int idx){
 if(busy()||cam::active())return false;recorded=idx>=0;path[0]=0;
 if(recorded){if((U)idx>=cam::recordCount)return false;U len=cam::strLength(cam::records[idx].path);if(len>=sizeof path)return false;memcpy(path,cam::records[idx].path,len+1);}
 netStage=netError=bytes=packets=drops=codec=units=httpCode=rtspCode=setupCode=playCode=0;clipReady=clipFrames=clipBytes=clipIoError=0;clip.reset();hevcKeys=hevcDepth=hevcProfile=0;targetCount=targetIndex=configN=0;haveSps=havePps=startedDecoder=false;dimensions={};rtp.reset();ts.reset();nd::reset();
 __atomic_store_n(&running,1,__ATOMIC_RELEASE);HANDLE h=CreateThread(0,0,work,0,0,0);if(!h){running=0;fail(0xeeee002b);return false;}CloseHandle(h);return true;
}
}


