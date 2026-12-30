/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "protocol.h"
namespace cam {
struct Gateway {U ip,local;};
static Gateway gateways[8]; static U count,adapterError;
static int codes[2],errors[2]; static U phase;
static void survey() {
    count=0; memset(gateways,0,sizeof gateways); adapterError=~0u;
    HANDLE lib=LoadLibraryW(L"iphlpapi.dll"); if(!lib)return;
    typedef U (*Fn)(void*,U*);
    Fn get=(Fn)GetProcAddressW(lib,L"GetAdaptersInfo");
    alignas(8) static unsigned char buf[32768]; U size=sizeof buf;
    memset(buf,0,sizeof buf);
    if(get) adapterError=get(buf,&size);
    if(!adapterError && size<=sizeof buf){
        const unsigned char *p=buf;
        for(U i=0;i<32 && p && count<8;i++){
            U off=(U)p-(U)buf;
            if(off>size||size-off<0x1e8||(off&3))break;
            U ip=0,gw=0,mask=0;
            if(parseIp((const char*)p+0x1b0,ip)&&parseIp((const char*)p+0x1c0,mask)&&parseIp((const char*)p+0x1d8,gw)&&privateIp(ip)&&privateIp(gw)&&ip!=gw&&mask&&(ip&mask)==(gw&mask)){
                bool duplicate=false;for(U j=0;j<count;j++)if(gateways[j].ip==gw)duplicate=true;
                if(!duplicate)gateways[count++]={gw,ip};
            }
            const unsigned char *next=*(const unsigned char *const*)p;if(next==p)break;p=next;
        }
    }
    FreeLibrary(lib);
}
static struct {
 int (*startup)(unsigned short,void*),(*cleanup)(); U (*open)(int,int,int);
 int (*bind)(U,const void*,int),(*connect)(U,const void*,int),(*recv)(U,void*,int,int),(*send)(U,const void*,int,int),(*close)(U),(*select)(int,void*,void*,void*,const void*),(*control)(U,long,U*),(*error)(),(*state)(U,int,int,void*,int*);
} api;
static HANDLE dll; static bool initialized;
static const U none=~0u;
static U sock=none, target, local, which, started, offset, length, received;
static char request[160], response[256];
static bool active(){return phase>=1&&phase<=3;}
static U fault(){return api.error?(U)api.error():0;}
static bool init(){
 if(!dll)dll=LoadLibraryW(L"ws2.dll");if(!dll)return false;
 const struct {void **p; const wchar_t *n;} f[]={
 {(void**)&api.startup,L"WSAStartup"},{(void**)&api.cleanup,L"WSACleanup"},{(void**)&api.open,L"socket"},{(void**)&api.bind,L"bind"},{(void**)&api.connect,L"connect"},{(void**)&api.recv,L"recv"},{(void**)&api.send,L"send"},{(void**)&api.close,L"closesocket"},{(void**)&api.select,L"select"},{(void**)&api.control,L"ioctlsocket"},{(void**)&api.error,L"WSAGetLastError"},{(void**)&api.state,L"getsockopt"}};
 for(auto &x:f)if(!(*x.p=GetProcAddressW(dll,x.n)))return false;
 alignas(8) static char wsa[1024];if(api.startup(0x0202,wsa))return false;initialized=true;return true;
}
struct Address{alignas(4) unsigned char b[16];};
static Address address(U ip,U port){Address a={};a.b[0]=2;a.b[2]=port>>8;a.b[3]=port;for(U i=0;i<4;i++)a.b[4+i]=ip>>(24-8*i);return a;}
static void closeSocket(){if(sock!=none){api.close(sock);sock=none;}}
static void stop(U state){closeSocket();if(initialized){api.cleanup();initialized=false;}phase=state;}
static void append(const char *s){while(*s&&length<sizeof request-1)request[length++]=*s++;}
static void decimal(U x){if(x>=100)request[length++]=(char)('0'+x/100);if(x>=10)request[length++]=(char)('0'+x/10%10);request[length++]=(char)('0'+x%10);}
static void host(){for(U i=0;i<4;i++){if(i)append(".");decimal((target>>(24-i*8))&255);}}
static void next();
static void finish(int code,int error){codes[which]=code;errors[which]=error;closeSocket();if(which==0){which=1;next();}else stop(4);}
static void next(){
    started=GetTickCount();offset=length=received=0;
    if(which==0){append("GET / HTTP/1.0\r\nHost: ");host();append("\r\nConnection: close\r\n\r\n");}
    else {append("OPTIONS rtsp://");host();append(":554/ RTSP/1.0\r\nCSeq: 1\r\n\r\n");}
    sock=api.open(2,1,6);if(sock==none){finish(0,fault());return;}
    U on=1;Address src=address(local,0),dst=address(target,which?554:80);
    if(api.control(sock,(long)0x8004667e,&on)||api.bind(sock,src.b,16)){finish(0,fault());return;}
    phase=1;
    if(api.connect(sock,dst.b,16)==0)phase=2;
    else {U e=fault();if(e!=10035&&e!=10036&&e!=10037)finish(0,e);}
}
static void start(U index){
    if(index>=count||active())return;
    Gateway selected=gateways[index];survey();
    bool still=false;for(U i=0;i<count;i++)if(gateways[i].ip==selected.ip&&gateways[i].local==selected.local)still=true;
    codes[0]=codes[1]=errors[0]=errors[1]=0;
    if(!still||!init()){stop(5);return;}target=selected.ip;local=selected.local;which=0;next();
}
static void tick(){
 if(!active())return;
 if(GetTickCount()-started>=4000){finish(0,10060);return;}
 if(phase==1){
    struct Set{U count,s[1];};Set good={1,{sock}},bad={1,{sock}};int tv[2]={0,0};
    int n=api.select(0,0,&good,&bad,tv);
    if(n<0){finish(0,fault());return;}if(!n)return;
    int e=0,k=4;if(api.state(sock,0xffff,0x1007,&e,&k)||e||!good.count){finish(0,e?e:fault());return;}phase=2;
 }
 if(phase==2){int n=api.send(sock,request+offset,length-offset,0);if(n>0){offset+=(U)n;if(offset==length)phase=3;}else if(!n||fault()!=10035){finish(0,n?fault():0);return;}}
 if(phase==3){
    int n=api.recv(sock,response+received,sizeof response-received,0);
    if(n>0){received+=(U)n;int code=status(response,received,which!=0);if(code){finish(code,0);return;}if(received==sizeof response)finish(-1,0);}
    else if(!n||fault()!=10035)finish(received?-1:0,n?fault():0);
 }
}
}
