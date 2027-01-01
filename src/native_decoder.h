/* SPDX-License-Identifier: GPL-3.0-or-later
 * Renesas OMX ABI and state sequence adapted from aaayd/SensusAndroidAutoPlus src/video.c (GPL-3.0).
 * A single bounded experimental decoder; no automatic recovery after a failed startup.
 */
#pragma once
#include "media_protocol.h"
namespace nd {
using mp::U;using mp::B;
static volatile U frames=0,fed=0,stage=0,error=0,stopFlag=0,frameGen=0,frameLock=0;
static volatile U width=0,height=0,hevc=0;
static wchar_t frameUrl[340000];static U frameLen;
static B bmp[320*240*3+54+4];
static U lastFrame;
static bool stopping(){return __atomic_load_n(&stopFlag,__ATOMIC_ACQUIRE)!=0;}
static void stop(){__atomic_store_n(&stopFlag,1,__ATOMIC_RELEASE);}
static void lock(volatile U &l){while(__atomic_exchange_n(&l,1,__ATOMIC_ACQUIRE))Sleep(1);}
static void unlock(volatile U &l){__atomic_store_n(&l,0,__ATOMIC_RELEASE);}
static void reset(){frames=fed=stage=error=width=height=hevc=0;lastFrame=0;__atomic_store_n(&stopFlag,0,__ATOMIC_RELEASE);}
static void le(B*p,U v,U n){for(U i=0;i<n;++i)p[i]=(B)(v>>(i*8));}
static B clamp(int x){return (B)(x<0?0:x>255?255:x);}
static void snapshot(const B*y,const B*uv,U stride,const mp::Size &sz){
 U w=sz.cw<=320?sz.cw:320,h=sz.ch*w/sz.cw;if(h>240){h=240;w=sz.cw*h/sz.ch;}if(w<2||h<2)return;
 U line=(w*3+3)&~3u,total=54+line*h;if(total>sizeof bmp)return;
 memset(bmp,0,total);bmp[0]='B';bmp[1]='M';le(bmp+2,total,4);le(bmp+10,54,4);le(bmp+14,40,4);le(bmp+18,w,4);le(bmp+22,h,4);le(bmp+26,1,2);le(bmp+28,24,2);le(bmp+34,line*h,4);
 for(U j=0;j<h;++j){U sy=sz.y+j*sz.ch/h;B *o=bmp+54+(h-1-j)*line;for(U i=0;i<w;++i){U sx=sz.x+i*sz.cw/w;int c=(int)y[sy*stride+sx]-16;if(c<0)c=0;U a=(sy/2)*stride+(sx&~1u);int d=(int)uv[a]-128,e=(int)uv[a+1]-128;*o++=clamp((298*c+516*d+128)>>8);*o++=clamp((298*c-100*d-208*e+128)>>8);*o++=clamp((298*c+409*e+128)>>8);}}
 if(__atomic_exchange_n(&frameLock,1,__ATOMIC_ACQUIRE))return;
 const char *prefix="data:image/bmp;base64,",*a="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";U at=0;while(*prefix)frameUrl[at++]=*prefix++;
 for(U i=0;i<total;i+=3){U v=(U)bmp[i]<<16|(i+1<total?(U)bmp[i+1]<<8:0)|(i+2<total?bmp[i+2]:0);frameUrl[at++]=a[v>>18];frameUrl[at++]=a[(v>>12)&63];frameUrl[at++]=i+1<total?a[(v>>6)&63]:'=';frameUrl[at++]=i+2<total?a[v&63]:'=';}
 frameUrl[at]=0;frameLen=at;__atomic_add_fetch(&frameGen,1,__ATOMIC_RELEASE);unlock(frameLock);
}
enum { LOADED=1,IDLE=2,RUN=3, CMD_STATE=0, P_INIT=0x01000004,P_PORT=0x02000001,P_FORMAT=0x06000001,P_STORE=0x7f005000,NV12=0x15,END_FRAME=0x10,MAX=32 };
struct Buffer {U size,version;B *data;U room,filled,offset;void *app,*platform,*in_private,*out_private,*mark,*mark_data;U ticks,pad,time_lo,time_hi,flags,out_port,in_port;};
struct Omx {U size,version;void *component,*app,*get_version;int(*command)(Omx*,U,U,void*);int(*get)(Omx*,U,void*);int(*set)(Omx*,U,void*);void *get_config,*set_config,*extension;int(*state)(Omx*,U*);void *tunnel,*use;int(*allocate)(Omx*,Buffer**,U,void*,U);int(*release)(Omx*,U,Buffer*);int(*empty)(Omx*,Buffer*);int(*fill)(Omx*,Buffer*);};
static_assert(__builtin_offsetof(Buffer,flags)==0x40&&__builtin_offsetof(Omx,empty)==0x40,"OMX ABI");
static HANDLE lib;
static int(*init)(),(*deinit)(),(*getHandle)(Omx**,const char*,void*,void*),(*freeHandle)(Omx*);
static Omx *dec;static bool initialized,marked,open;
static mp::Size size;
static U port[2][24],firstPort;
static Buffer *all[2][MAX],*freeIn[MAX],*fullOut[64];
static U inPut,inGet,outPut,outGet;static volatile U lk=0,state=LOADED,callbackError=0;
static int event(Omx*,void*,U what,U a,U b,void*){if(what==0&&a==CMD_STATE)__atomic_store_n(&state,b,__ATOMIC_RELEASE);else if(what==1&&a!=0x80001005u)__atomic_store_n(&callbackError,a,__ATOMIC_RELEASE);return 0;}
static int emptied(Omx*,void*,Buffer*b){lock(lk);if(inPut-inGet<MAX)freeIn[inPut++%MAX]=b;else callbackError=0xeeee0001u;unlock(lk);return 0;}
static int filled(Omx*,void*,Buffer*b){lock(lk);if(outPut-outGet<64)fullOut[outPut++%64]=b;else callbackError=0xeeee0002u;unlock(lk);return 0;}
static void *const callbacks[3]={(void*)event,(void*)emptied,(void*)filled};
static void markerPath(wchar_t *w){wsprintfW(w,L"%sdashcam-decoder.try",g_dir);}
static bool marker(){
 wchar_t w[320];markerPath(w);if(GetFileAttributesW(w)!=~0u){error=0xeeee0010;return false;}
 HANDLE h=CreateFileW(w,0x40000000u,0,0,2,0x80000080u,0);
 if(!h||h==INVALID_HANDLE_VALUE){error=0xeeee0011;return false;}
 DWORD put=0;bool ok=WriteFile(h,"1",1,&put,0)&&put==1&&FlushFileBuffers(h);CloseHandle(h);if(!ok){DeleteFileW(w);error=0xeeee0011;return false;}marked=true;return true;
}
static bool check(int e){if(e){error=(U)e;return false;}return true;}
static bool waitState(U want,bool cancel=true){for(U t=GetTickCount();GetTickCount()-t<2000;){if(__atomic_load_n(&state,__ATOMIC_ACQUIRE)==want)return true;if(cancel&&stopping())return false;Sleep(5);}error=0xeeee0012;return false;}
static bool close(){
 bool clean=true;open=false;
 if(dec){
  if(state==RUN){if(dec->command(dec,CMD_STATE,IDLE,0)||!waitState(IDLE,false))clean=false;}
  if(state==IDLE){if(dec->command(dec,CMD_STATE,LOADED,0))clean=false;}
  for(U k=0;k<2;k++)for(U i=0;i<MAX;i++)if(all[k][i]){if(dec->release(dec,firstPort+k,all[k][i]))clean=false;all[k][i]=0;}
  if(state!=LOADED&&!waitState(LOADED,false))clean=false;
  if(freeHandle(dec))clean=false;dec=0;
 }
 if(initialized&&deinit&&deinit())clean=false;initialized=false;
 if(marked&&clean){wchar_t w[320];markerPath(w);if(DeleteFileW(w))marked=false;else clean=false;}
 if(!clean){marked=false;if(!error)error=0xeeee0013;}return clean;
}
static bool nameHas(const char *n,const char *q){
 for(U i=0;n[i];++i){U j=0;while(q[j]&&n[i+j]){char c=n[i+j];if(c>='A'&&c<='Z')c+=32;if(c!=q[j])break;++j;}if(!q[j])return true;}return false;
}
// Enumerate advertised component names, never open an unknown decoder.
static void probeHevc(){
 hevc=3;if(stopping()||dec||initialized)return;
 if(!lib)lib=LoadLibraryW(L"libomxr_core.dll");if(!lib)return;
 auto list=(int(*)(char*,U,U))GetProcAddressW(lib,L"OMX_ComponentNameEnum");
 init=(int(*)())GetProcAddressW(lib,L"OMX_Init");deinit=(int(*)())GetProcAddressW(lib,L"OMX_Deinit");
 if(!list||!init||!deinit)return;if(!marker())return;
 if(init())return;initialized=true;
 for(U i=0;i<64&&!stopping();++i){char name[128]={};int e=list(name,sizeof name,i);name[127]=0;if(e){if((U)e==0x80001013u)hevc=2;break;}if(nameHas(name,"hevc")||nameHas(name,"h265")||nameHas(name,"h.265")){hevc=1;break;}}
}
static bool start(const mp::Size &s){
 size=s;width=s.cw;height=s.ch;
 if(s.w>1920||s.h>1088||s.x+s.cw>s.w||s.y+s.ch>s.h){error=0xeeee0014;return false;}
 stage=1;if(!lib)lib=LoadLibraryW(L"libomxr_core.dll");if(!lib){error=0xeeee0015;return false;}
 init=(int(*)())GetProcAddressW(lib,L"OMX_Init");deinit=(int(*)())GetProcAddressW(lib,L"OMX_Deinit");getHandle=(int(*)(Omx**,const char*,void*,void*))GetProcAddressW(lib,L"OMX_GetHandle");freeHandle=(int(*)(Omx*))GetProcAddressW(lib,L"OMX_FreeHandle");
 if(!init||!deinit||!getHandle||!freeHandle){error=0xeeee0016;return false;}
 if(!marker())return false;
 memset(all,0,sizeof all);inPut=inGet=outPut=outGet=callbackError=0;state=LOADED;
 if(!check(init()))return false;initialized=true;
 stage=2;if(!check(getHandle(&dec,"OMX.RENESAS.VIDEO.DECODER.H264",0,(void*)callbacks))||!dec){if(!error)error=0xeeee0017;return false;}
 U ports[4]={16,0};if(!check(dec->get(dec,P_INIT,ports)))return false;firstPort=ports[3];if(ports[2]<2||firstPort>65530){error=0xeeee0018;return false;}
 for(U k=0;k<2;++k){U*p=port[k];memset(p,0,sizeof port[k]);p[0]=0x60;p[2]=firstPort+k;if(!check(dec->get(dec,P_PORT,p)))return false;p[12]=s.w;p[13]=s.h;if(k){p[14]=(s.w+31)&~31u;p[15]=(s.h+31)&~31u;p[20]=NV12;}if(!check(dec->set(dec,P_PORT,p)))return false;}
 U fmt[7]={0x1c,0,firstPort+1,0,0,NV12,0},unit[4]={16,0,firstPort,0};dec->set(dec,P_FORMAT,fmt);if(!dec->get(dec,P_STORE,unit)){unit[3]=0;dec->set(dec,P_STORE,unit);}
 U budget=0;for(U k=0;k<2;++k){U*p=port[k];p[0]=0x60;p[2]=firstPort+k;if(!check(dec->get(dec,P_PORT,p)))return false;if(!p[4]||p[4]>MAX||!p[6]||p[6]>8u*1024*1024||p[4]*p[6]>24u*1024*1024-budget){error=0xeeee0019;return false;}budget+=p[4]*p[6];}
 if(port[1][20]!=NV12){error=0xeeee001a;return false;}
 stage=3;if(!check(dec->command(dec,CMD_STATE,IDLE,0)))return false;
 for(U k=0;k<2;++k)for(U i=0;i<port[k][4];++i){if(stopping())return false;Buffer *b=0;if(!check(dec->allocate(dec,&b,firstPort+k,0,port[k][6]))||!b){if(!error)error=0xeeee001b;return false;}all[k][i]=b;if(!k)freeIn[inPut++%MAX]=b;}
 if(!waitState(IDLE)||!check(dec->command(dec,CMD_STATE,RUN,0))||!waitState(RUN))return false;
 for(U i=0;i<port[1][4];++i)if(!check(dec->fill(dec,all[1][i])))return false;
 stage=4;open=true;return true;
}
static void drain(){
 if(!open||!dec)return;
 while(!stopping()){
  Buffer *b=0;lock(lk);if(outGet!=outPut)b=fullOut[outGet++%64];unlock(lk);if(!b)break;
  U stride=port[1][14],rows=port[1][15]?port[1][15]:port[1][13];
  if(b->filled&&b->data&&stride>=size.x+size.cw&&rows>=size.y+size.ch&&stride<=4096&&rows<=2160&&b->offset<=b->room){
   U needed=stride*rows+stride*((size.y+size.ch+1)/2);
   if(needed<=b->room-b->offset&&needed<=b->filled){__atomic_add_fetch(&frames,1,__ATOMIC_RELAXED);U t=GetTickCount();if(!lastFrame||t-lastFrame>=250){lastFrame=t;snapshot(b->data+b->offset,b->data+b->offset+stride*rows,stride,size);}}
  }
  if(!check(dec->fill(dec,b)))break;
 }
 if(callbackError&&!error)error=callbackError;
}
static bool feed(const B*p,U n){
 if(!open||!dec||!n)return false;
 while(n&&!stopping()){
  Buffer *b=0;U t=GetTickCount();while(!b&&!stopping()&&GetTickCount()-t<500){drain();lock(lk);if(inGet!=inPut)b=freeIn[inGet++%MAX];unlock(lk);if(!b)Sleep(2);}
  if(!b||!b->room||!b->data){if(!stopping())error=0xeeee001c;return false;}
  U k=n<b->room?n:b->room;memcpy(b->data,p,k);b->filled=k;b->offset=b->ticks=b->time_lo=b->time_hi=0;b->flags=k==n?END_FRAME:0;
  int e=dec->empty(dec,b);for(U i=0;e==(int)0x80001011u&&i<20&&!stopping();++i){Sleep(5);e=dec->empty(dec,b);}if(!check(e))return false;p+=k;n-=k;
 }if(!n){++fed;drain();return true;}return false;
}
}
