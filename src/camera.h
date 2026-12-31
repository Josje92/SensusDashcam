/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "protocol.h"
#include "permit.h"
#include "rtsp_session.h"
#include "recordings.h"
#include "retry.h"
#include "firewall.h"
namespace cam {
struct Gateway {U ip,local;};
static Gateway gateways[8]; static U count,adapterError=~0u;
static U surveys;
static const U mangoalIp=0xc0a801feu;
static int codes[5],errors[5]; static U phase, xmlMatch, sdpMatch, chosenLocal, testedTarget;
static U tcp[5],attempts[5],plan[5],cursor,limit=2,registrations; static int firstError[5];
static int groupGrant; static bool groupRtsp;
static bool usePermit,scopedPermit,lastScoped; static U scopedSince;
static int grant[5],grantDetail[5],socketStage[5];
static void survey() {
    ++surveys; count=0; memset(gateways,0,sizeof gateways); adapterError=~0u;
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
static int (*sockname)(U,void*,int*);
static const U none=~0u;
static U sock=none, target, local, which, started, offset, length, received;
static char request[640], response[8192];
static char fileResponse[524288];static Recording records[maxRecords];static U recordCount,fileState;static int fileStatus=-999;
static int videoCodec, payloadType, setupCode, playCode, rtpProof, sessionError;
static U streamStage;
static char track[200], session[100], baseUri[200], setupUri[200], playUri[3][200];static U playCount,playAttempt,firstPlayCode;static U fileBytes,filePaths,fileRevision,streamRevision;static char filePreview[240],playPrefix[100];static U playEarlyRtp;
static bool active(){return (phase>=1&&phase<=3)||phase==7||phase==8||phase==9;}
static U fault(){return api.error?(U)api.error():0;}
static bool init(){
 if(!dll)dll=LoadLibraryW(L"ws2.dll");if(!dll)return false;
 const struct {void **p; const wchar_t *n;} f[]={
 {(void**)&api.startup,L"WSAStartup"},{(void**)&api.cleanup,L"WSACleanup"},{(void**)&api.open,L"socket"},{(void**)&api.bind,L"bind"},{(void**)&api.connect,L"connect"},{(void**)&api.recv,L"recv"},{(void**)&api.send,L"send"},{(void**)&api.close,L"closesocket"},{(void**)&api.select,L"select"},{(void**)&api.control,L"ioctlsocket"},{(void**)&api.error,L"WSAGetLastError"},{(void**)&api.state,L"getsockopt"}};
 for(auto &x:f)if(!(*x.p=GetProcAddressW(dll,x.n)))return false;
 sockname=(int(*)(U,void*,int*))GetProcAddressW(dll,L"getsockname");
 alignas(8) static char wsa[1024];if(api.startup(0x0202,wsa))return false;initialized=true;return true;
}
struct Address{alignas(4) unsigned char b[16];};
static Address address(U ip,U port){Address a={};a.b[0]=2;a.b[2]=port>>8;a.b[3]=port;for(U i=0;i<4;i++)a.b[4+i]=ip>>(24-8*i);return a;}
static void closeSocket(){if(sock!=none){api.close(sock);sock=none;}}
static void stop(U state){if(state==6&&which==4&&active())fileState=4;closeSocket();permit::release();if(initialized){api.cleanup();initialized=false;}if(scopedPermit){fw::close();scopedPermit=false;}phase=state;}
static void append(const char *s){while(*s&&length<sizeof request-1)request[length++]=*s++;}
static void decimal(U x){if(x>=100)request[length++]=(char)('0'+x/100);if(x>=10)request[length++]=(char)('0'+x/10%10);request[length++]=(char)('0'+x%10);}
static void host(){for(U i=0;i<4;i++){if(i)append(".");decimal((target>>(24-i*8))&255);}}
static void next();
static bool rtsp(){return which==1||which==3;}
static void connected(){
    tcp[which]=1; phase=2;socketStage[which]=4;
    if(sockname){Address a={};int n=16;if(!sockname(sock,a.b,&n)&&n==16)chosenLocal=(U)a.b[4]<<24|(U)a.b[5]<<16|(U)a.b[6]<<8|a.b[7];}
}
static int currentCode(){return status(which==4?fileResponse:response,received,rtsp());}
static void fingerprint(){
    if(which==2 && contains(response,received,"<Cmd>3012</Cmd>") && contains(response,received,"<Status>"))xmlMatch=1;
    if(which==3 && contains(response,received,"m=video") && contains(response,received,"v=0"))sdpMatch=1;
}
static void finish(int code,int error){
    if(error && !firstError[which])firstError[which]=error;
    codes[which]=code;errors[which]=error;
    // Retry only before a valid response / RTSP session and only while a registration is not refused.
    if(which>=2&&retrySocket(usePermit,groupGrant,attempts[which],code,received,which==3&&streamStage,error)){
        closeSocket();started=GetTickCount();phase=8;if(which==4)fileState=0;return;
    }
    if(which==4 && !fileState)fileState=4;
    closeSocket();
    bool wasRtsp=rtsp();
    if(++cursor>=limit){stop(4);return;}
    which=plan[cursor];received=0;
    if(rtsp()!=wasRtsp){permit::release();groupGrant=0;}
    next();
}
static void openSocket();
static void streamFinish(int why){sessionError=why;finish(codes[3],0);}
static void startStreamRequest(U stage){
    streamStage=stage;offset=length=received=0;started=GetTickCount();phase=2;
    if(stage==1){append("SETUP ");append(setupUri);
        append(" RTSP/1.0\r\nCSeq: 3\r\nTransport: RTP/AVP/TCP;unicast;interleaved=0-1\r\n\r\n");}
    else {playPrefix[0]=0;++streamRevision;append("PLAY ");append(playUri[playAttempt]);append(" RTSP/1.0\r\nCSeq: ");decimal(4+playAttempt);append("\r\nSession: ");append(session);append("\r\n\r\n");}
}
static void teardown(){
    if(!session[0]||sock==none)return;
    length=0;append("TEARDOWN ");append(playCount?playUri[playAttempt]:setupUri);append(" RTSP/1.0\r\nCSeq: ");decimal(5+playAttempt);append("\r\nSession: ");append(session);append("\r\n\r\n");api.send(sock,request,length,0);
}
static void inspectStream(){
    // Some firmware sends interleaved RTP before its PLAY acknowledgement.
    // Read binary frames at the front of the buffer instead of treating them as RTSP headers.
    if(streamStage==2){
        if(!playPrefix[0]&&received){
            const char *hex="0123456789ABCDEF";U n=received<32?received:32;
            for(U i=0;i<n;i++){unsigned char x=response[i];playPrefix[i*3]=hex[x>>4];playPrefix[i*3+1]=hex[x&15];playPrefix[i*3+2]=' ';}
            playPrefix[n*3]=0;++streamRevision;
        }
        while(received){
            if(response[0]=='\r'||response[0]=='\n'){for(U i=1;i<received;i++)response[i-1]=response[i];--received;continue;}
            if(response[0]!='
        int frame=messageLength(response,received,sizeof response);if(frame<0){streamFinish(1);return;}if(!frame)return;
        int code=status(response,(U)frame,true);
        Span data={response,(U)frame};
        if(streamStage==0){
            codes[3]=code;
            if(code!=200){finish(code,0);return;}
            if(!videoTrack(bodyOf(data),track,sizeof track,videoCodec,payloadType)){streamFinish(2);return;}
            Span base=header(data,"Content-Base:");
            if(!base.p)base=header(data,"Content-Location:");
            if(base.p&&cameraUri(base)){if(!tokenCopy(base,baseUri,sizeof baseUri,true)){streamFinish(2);return;}}
            else {const char *fallback="rtsp://192.168.1.254:554/novatek/sub";tokenCopy({fallback,(U)strLength(fallback)},baseUri,sizeof baseUri,true);}
            if(!resolveControl(baseUri,{track,strLength(track)},setupUri,sizeof setupUri)){streamFinish(2);return;}
            playCount=playTargets(bodyOf(data),baseUri,setupUri,playUri);
            if(!playCount){streamFinish(2);return;}
            startStreamRequest(1);return;
        }
        if(streamStage==1){
            setupCode=code;Span transport=header(data,"Transport:");
            if(code!=200||!sessionId(data,session,sizeof session)||!contains(transport.p,transport.n,"interleaved=0-1")){teardown();streamFinish(3);return;}
            startStreamRequest(2);return;
        }
        playCode=code;if(!firstPlayCode&&code>0)firstPlayCode=(U)code;
        if(code!=200){
            if((code==404||code==459||code==460)&&playAttempt+1<playCount){++playAttempt;startStreamRequest(2);return;}
            teardown();streamFinish(4);return;
        }
        U remain=received-(U)frame;for(U i=0;i<remain;i++)response[i]=response[i+frame];received=remain;streamStage=3;started=GetTickCount();
    }
    while(received){
        int n=interleavedPacket(response,received,payloadType);
        if(n==1){rtpProof=1;teardown();streamFinish(0);return;}
        if(n<0){teardown();streamFinish(5);return;}if(!n)return;
        U remain=received-(U)n;for(U i=0;i<remain;i++)response[i]=response[i+n];received=remain;
    }
}
static void advancePermit(int result){
    groupGrant=result;grant[which]=result;
    grantDetail[which]=result==-5?permit::connection:result==-6?permit::control:result==-7?permit::callbackStatus:0;
    if(result==3){phase=7;return;}
    if(result<0){finish(0,0);return;}
    started=GetTickCount();phase=9; // grace period for the normal route to settle
}
static void next(){
    received=0;
    if(usePermit){
        if(!groupGrant){groupRtsp=rtsp();++registrations;advancePermit(permit::start(groupRtsp));return;}
        if(groupGrant<0){advancePermit(groupGrant);return;}
        int result=permit::poll();groupGrant=result;grant[which]=result;
        if(result<0){advancePermit(result);return;}
        openSocket();return;
    }
    openSocket();
}
static void openSocket(){
    ++attempts[which];started=GetTickCount();offset=length=received=0;
    if(which==0||which==2||which==4){append(which==0?"GET / HTTP/1.0\r\nHost: ":which==4?"GET /?custom=1&cmd=3015 HTTP/1.0\r\nHost: ":"GET /?custom=1&cmd=3012 HTTP/1.0\r\nHost: ");host();append("\r\nConnection: close\r\n\r\n");}
    else if(which==1){append("OPTIONS rtsp://");host();append(":554/ RTSP/1.0\r\nCSeq: 1\r\n\r\n");}
    else {append("DESCRIBE rtsp://");host();append(":554/novatek/sub RTSP/1.0\r\nCSeq: 2\r\nAccept: application/sdp\r\n\r\n");}
    socketStage[which]=1;sock=api.open(2,1,6);if(sock==none){finish(0,fault());return;}
    socketStage[which]=2;U on=1;Address src=address(local,0),dst=address(target,rtsp()?554:80);
    if(api.control(sock,(long)0x8004667e,&on)||(local&&api.bind(sock,src.b,16))){finish(0,fault());return;}
    phase=1;socketStage[which]=3;
    if(api.connect(sock,dst.b,16)==0)connected();
    else {U e=fault();if(e!=10035&&e!=10036&&e!=10037)finish(0,e);}
}
static void reset(){
    memset(codes,0,sizeof codes);memset(errors,0,sizeof errors);memset(tcp,0,sizeof tcp);memset(grant,0,sizeof grant);memset(grantDetail,0,sizeof grantDetail);memset(socketStage,0,sizeof socketStage);
    memset(attempts,0,sizeof attempts);memset(firstError,0,sizeof firstError);groupGrant=0;registrations=cursor=0;
    xmlMatch=sdpMatch=chosenLocal=0;which=0;streamStage=0;videoCodec=setupCode=playCode=rtpProof=sessionError=0;payloadType=-1;track[0]=session[0]=baseUri[0]=setupUri[0]=0;playCount=playAttempt=firstPlayCode=playEarlyRtp=0;playPrefix[0]=0;fileBytes=filePaths=0;filePreview[0]=0;++fileRevision;++streamRevision;
}
static void begin(U ip,U bindIp,bool known,bool registered=false){
    if(fw::eng)return;
    lastScoped=false;usePermit=registered;
    reset();testedTarget=ip;
    // Group same-transport requests under one registration. Put the useful camera queries first.
    if(known&&registered){limit=5;plan[0]=2;plan[1]=4;plan[2]=0;plan[3]=3;plan[4]=1;recordCount=fileState=0;fileStatus=-999;}
    else if(known){limit=4;plan[0]=0;plan[1]=1;plan[2]=2;plan[3]=3;}
    else {limit=2;plan[0]=0;plan[1]=1;}
    which=plan[0];
    if(!init()){stop(5);return;}target=ip;local=bindIp;next();
}
static void start(U index){
    if(index>=count||active())return;
    Gateway selected=gateways[index];survey();
    bool still=false;for(U i=0;i<count;i++)if(gateways[i].ip==selected.ip&&gateways[i].local==selected.local)still=true;
    if(!still){reset();testedTarget=selected.ip;stop(5);return;}
    begin(selected.ip,selected.local,false);
}
static void startKnown(bool registered){
    if(active())return;
    // Explicit user-selected target from the dashcam's Wi-Fi settings. No adapter API required.
    // OS selects the route. No changes to Wi-Fi, routing or firewall.
    begin(mangoalIp,0,true,registered);
}
static void startFiles(){
 if(active()||fw::eng)return;
 lastScoped=false;usePermit=true;reset();limit=2;plan[0]=2;plan[1]=4;which=2;recordCount=fileState=0;fileStatus=-999;
 testedTarget=target=mangoalIp;local=0;
 if(!init()){fileState=4;stop(5);return;}next();
}
static void startScoped(bool filesOnly=false){
 if(active()||fw::eng)return;
 lastScoped=true;usePermit=false;reset();limit=filesOnly?2:5;plan[0]=2;plan[1]=4;plan[2]=0;plan[3]=3;plan[4]=1;
 which=2;recordCount=fileState=0;fileStatus=-999;testedTarget=target=mangoalIp;local=0;
 if(!fw::start()){stop(5);return;}
 scopedPermit=true;scopedSince=GetTickCount();
 if(!init()){stop(5);return;}next();
}
static void finishFiles(int error,bool complete){
 int code=currentCode();Span data={fileResponse,received};Span body=bodyOf(data);
 recordCount=code==200?parseRecordings(body,records,maxRecords):0;
 fileBytes=body.n;filePaths=0;Span rest=body;int at;
 while((at=find(rest,"<FPATH>"))>=0){++filePaths;rest=cut(rest,(U)at+7);}
 U previewLen=body.n<sizeof filePreview-1?body.n:sizeof filePreview-1;
 for(U i=0;i<previewLen;i++){unsigned char x=body.p[i];filePreview[i]=x>=32&&x<127?(char)x:(x==10||x==13||x==9?' ':'.');}
 filePreview[previewLen]=0;++fileRevision;
 int a=find(body,"<Status>"),b=find(body,"</Status>");
 if(a>=0&&b>a+8){Span val=trim({body.p+a+8,(U)(b-a-8)});bool neg=val.n&&val.p[0]=='-';int x=number(neg?cut(val,1):val);if(x>=0)fileStatus=neg?-x:x;}
 fileState=recordCount?(complete?1:2):code==200&&complete?3:4;
 finish(code,error);
}
static void tick(){
 if(!active())return;
 if(scopedPermit&&GetTickCount()-scopedSince>=60000u){stop(6);return;}
 if(phase==7){advancePermit(permit::poll());return;}
 if(usePermit&&groupGrant>0){
    int result=permit::poll();groupGrant=result;grant[which]=result;
    if(result<0){advancePermit(result);return;}
 }
 if(phase==9){if(GetTickCount()-started>=1500)openSocket();return;}
 if(phase==8){if(GetTickCount()-started>=1500*attempts[which])openSocket();return;}
 if(GetTickCount()-started>=(which==4?12000u:6500u)){if(which==4){finishFiles(10060,false);return;}if(which==3&&(usePermit||scopedPermit)&&streamStage){teardown();streamFinish(6);return;}int code=currentCode();finish(code,code>0?0:10060);return;}
 if(phase==1){
    socketStage[which]=4;struct Set{U count,s[1];};Set good={1,{sock}},bad={1,{sock}};int tv[2]={0,0};
    int n=api.select(0,0,&good,&bad,tv);
    if(n<0){finish(0,fault());return;}if(!n)return;
    int e=0,k=4;if(api.state(sock,0xffff,0x1007,&e,&k)||e||!good.count){finish(0,e?e:fault());return;}connected();
 }
 if(phase==2){socketStage[which]=5;int n=api.send(sock,request+offset,length-offset,0);if(n>0){offset+=(U)n;if(offset==length)phase=3;}else if(!n||fault()!=10035){if(which==3&&(usePermit||scopedPermit)&&streamStage){teardown();streamFinish(7);return;}finish(0,n?fault():0);return;}}
 if(phase==3){
    socketStage[which]=6;char *buf=which==4?fileResponse:response;U cap=which==4?sizeof fileResponse:sizeof response;int n=api.recv(sock,buf+received,cap-received,0);
    if(n>0){
        received+=(U)n;int code=currentCode();
        if(which==4){Span data={fileResponse,received};Span body=bodyOf(data);Span len=header(data,"Content-Length:");int total=len.p?number(len):-1;if(code<0||(code>0&&code!=200)){finishFiles(0,true);return;}if(body.p&&total>=0&&body.n>=(U)total){finishFiles(0,true);return;}if(received==cap){finishFiles(0,false);return;}return;}
        if(which!=3||!streamStage)fingerprint();
        if(which==3&&(usePermit||scopedPermit)){inspectStream();return;}
        if(code<0 || (code>0&&(which<2 || (xmlMatch&&which==2) || (sdpMatch&&which==3))) || received==sizeof response){finish(code?code:-1,0);return;}
    } else if(!n||fault()!=10035){if(which==4){finishFiles(n?fault():0,!n);return;}if(which==3&&(usePermit||scopedPermit)&&streamStage){streamFinish(7);return;}int code=currentCode();finish(code?code:received?-1:0,n?fault():0);}
 }
}
}
)break;
            int n=interleavedPacket(response,received,payloadType);
            if(n==1){playEarlyRtp=1;rtpProof=1;teardown();streamFinish(0);return;}
            if(n<0){streamFinish(5);return;}if(!n)return;
            U remain=received-(U)n;for(U i=0;i<remain;i++)response[i]=response[i+n];received=remain;
        }
        if(!received)return;
    }
    if(streamStage<3){
        int frame=messageLength(response,received,sizeof response);if(frame<0){streamFinish(1);return;}if(!frame)return;
        int code=status(response,(U)frame,true);
        Span data={response,(U)frame};
        if(streamStage==0){
            codes[3]=code;
            if(code!=200){finish(code,0);return;}
            if(!videoTrack(bodyOf(data),track,sizeof track,videoCodec,payloadType)){streamFinish(2);return;}
            Span base=header(data,"Content-Base:");
            if(!base.p)base=header(data,"Content-Location:");
            if(base.p&&cameraUri(base)){if(!tokenCopy(base,baseUri,sizeof baseUri,true)){streamFinish(2);return;}}
            else {const char *fallback="rtsp://192.168.1.254:554/novatek/sub";tokenCopy({fallback,(U)strLength(fallback)},baseUri,sizeof baseUri,true);}
            if(!resolveControl(baseUri,{track,strLength(track)},setupUri,sizeof setupUri)){streamFinish(2);return;}
            playCount=playTargets(bodyOf(data),baseUri,setupUri,playUri);
            if(!playCount){streamFinish(2);return;}
            startStreamRequest(1);return;
        }
        if(streamStage==1){
            setupCode=code;Span transport=header(data,"Transport:");
            if(code!=200||!sessionId(data,session,sizeof session)||!contains(transport.p,transport.n,"interleaved=0-1")){teardown();streamFinish(3);return;}
            startStreamRequest(2);return;
        }
        playCode=code;if(!firstPlayCode&&code>0)firstPlayCode=(U)code;
        if(code!=200){
            if((code==404||code==459||code==460)&&playAttempt+1<playCount){++playAttempt;startStreamRequest(2);return;}
            teardown();streamFinish(4);return;
        }
        U remain=received-(U)frame;for(U i=0;i<remain;i++)response[i]=response[i+frame];received=remain;streamStage=3;started=GetTickCount();
    }
    while(received){
        int n=interleavedPacket(response,received,payloadType);
        if(n==1){rtpProof=1;teardown();streamFinish(0);return;}
        if(n<0){teardown();streamFinish(5);return;}if(!n)return;
        U remain=received-(U)n;for(U i=0;i<remain;i++)response[i]=response[i+n];received=remain;
    }
}
static void advancePermit(int result){
    groupGrant=result;grant[which]=result;
    grantDetail[which]=result==-5?permit::connection:result==-6?permit::control:result==-7?permit::callbackStatus:0;
    if(result==3){phase=7;return;}
    if(result<0){finish(0,0);return;}
    started=GetTickCount();phase=9; // grace period for the normal route to settle
}
static void next(){
    received=0;
    if(usePermit){
        if(!groupGrant){groupRtsp=rtsp();++registrations;advancePermit(permit::start(groupRtsp));return;}
        if(groupGrant<0){advancePermit(groupGrant);return;}
        int result=permit::poll();groupGrant=result;grant[which]=result;
        if(result<0){advancePermit(result);return;}
        openSocket();return;
    }
    openSocket();
}
static void openSocket(){
    ++attempts[which];started=GetTickCount();offset=length=received=0;
    if(which==0||which==2||which==4){append(which==0?"GET / HTTP/1.0\r\nHost: ":which==4?"GET /?custom=1&cmd=3015 HTTP/1.0\r\nHost: ":"GET /?custom=1&cmd=3012 HTTP/1.0\r\nHost: ");host();append("\r\nConnection: close\r\n\r\n");}
    else if(which==1){append("OPTIONS rtsp://");host();append(":554/ RTSP/1.0\r\nCSeq: 1\r\n\r\n");}
    else {append("DESCRIBE rtsp://");host();append(":554/novatek/sub RTSP/1.0\r\nCSeq: 2\r\nAccept: application/sdp\r\n\r\n");}
    socketStage[which]=1;sock=api.open(2,1,6);if(sock==none){finish(0,fault());return;}
    socketStage[which]=2;U on=1;Address src=address(local,0),dst=address(target,rtsp()?554:80);
    if(api.control(sock,(long)0x8004667e,&on)||(local&&api.bind(sock,src.b,16))){finish(0,fault());return;}
    phase=1;socketStage[which]=3;
    if(api.connect(sock,dst.b,16)==0)connected();
    else {U e=fault();if(e!=10035&&e!=10036&&e!=10037)finish(0,e);}
}
static void reset(){
    memset(codes,0,sizeof codes);memset(errors,0,sizeof errors);memset(tcp,0,sizeof tcp);memset(grant,0,sizeof grant);memset(grantDetail,0,sizeof grantDetail);memset(socketStage,0,sizeof socketStage);
    memset(attempts,0,sizeof attempts);memset(firstError,0,sizeof firstError);groupGrant=0;registrations=cursor=0;
    xmlMatch=sdpMatch=chosenLocal=0;which=0;streamStage=0;videoCodec=setupCode=playCode=rtpProof=sessionError=0;payloadType=-1;track[0]=session[0]=baseUri[0]=setupUri[0]=0;playCount=playAttempt=firstPlayCode=0;fileBytes=filePaths=0;filePreview[0]=0;++fileRevision;++streamRevision;
}
static void begin(U ip,U bindIp,bool known,bool registered=false){
    if(fw::eng)return;
    lastScoped=false;usePermit=registered;
    reset();testedTarget=ip;
    // Group same-transport requests under one registration. Put the useful camera queries first.
    if(known&&registered){limit=5;plan[0]=2;plan[1]=4;plan[2]=0;plan[3]=3;plan[4]=1;recordCount=fileState=0;fileStatus=-999;}
    else if(known){limit=4;plan[0]=0;plan[1]=1;plan[2]=2;plan[3]=3;}
    else {limit=2;plan[0]=0;plan[1]=1;}
    which=plan[0];
    if(!init()){stop(5);return;}target=ip;local=bindIp;next();
}
static void start(U index){
    if(index>=count||active())return;
    Gateway selected=gateways[index];survey();
    bool still=false;for(U i=0;i<count;i++)if(gateways[i].ip==selected.ip&&gateways[i].local==selected.local)still=true;
    if(!still){reset();testedTarget=selected.ip;stop(5);return;}
    begin(selected.ip,selected.local,false);
}
static void startKnown(bool registered){
    if(active())return;
    // Explicit user-selected target from the dashcam's Wi-Fi settings. No adapter API required.
    // OS selects the route. No changes to Wi-Fi, routing or firewall.
    begin(mangoalIp,0,true,registered);
}
static void startFiles(){
 if(active()||fw::eng)return;
 lastScoped=false;usePermit=true;reset();limit=2;plan[0]=2;plan[1]=4;which=2;recordCount=fileState=0;fileStatus=-999;
 testedTarget=target=mangoalIp;local=0;
 if(!init()){fileState=4;stop(5);return;}next();
}
static void startScoped(bool filesOnly=false){
 if(active()||fw::eng)return;
 lastScoped=true;usePermit=false;reset();limit=filesOnly?2:5;plan[0]=2;plan[1]=4;plan[2]=0;plan[3]=3;plan[4]=1;
 which=2;recordCount=fileState=0;fileStatus=-999;testedTarget=target=mangoalIp;local=0;
 if(!fw::start()){stop(5);return;}
 scopedPermit=true;scopedSince=GetTickCount();
 if(!init()){stop(5);return;}next();
}
static void finishFiles(int error,bool complete){
 int code=currentCode();Span data={fileResponse,received};Span body=bodyOf(data);
 recordCount=code==200?parseRecordings(body,records,maxRecords):0;
 fileBytes=body.n;filePaths=0;Span rest=body;int at;
 while((at=find(rest,"<FPATH>"))>=0){++filePaths;rest=cut(rest,(U)at+7);}
 U previewLen=body.n<sizeof filePreview-1?body.n:sizeof filePreview-1;
 for(U i=0;i<previewLen;i++){unsigned char x=body.p[i];filePreview[i]=x>=32&&x<127?(char)x:(x==10||x==13||x==9?' ':'.');}
 filePreview[previewLen]=0;++fileRevision;
 int a=find(body,"<Status>"),b=find(body,"</Status>");
 if(a>=0&&b>a+8){Span val=trim({body.p+a+8,(U)(b-a-8)});bool neg=val.n&&val.p[0]=='-';int x=number(neg?cut(val,1):val);if(x>=0)fileStatus=neg?-x:x;}
 fileState=recordCount?(complete?1:2):code==200&&complete?3:4;
 finish(code,error);
}
static void tick(){
 if(!active())return;
 if(scopedPermit&&GetTickCount()-scopedSince>=60000u){stop(6);return;}
 if(phase==7){advancePermit(permit::poll());return;}
 if(usePermit&&groupGrant>0){
    int result=permit::poll();groupGrant=result;grant[which]=result;
    if(result<0){advancePermit(result);return;}
 }
 if(phase==9){if(GetTickCount()-started>=1500)openSocket();return;}
 if(phase==8){if(GetTickCount()-started>=1500*attempts[which])openSocket();return;}
 if(GetTickCount()-started>=(which==4?12000u:6500u)){if(which==4){finishFiles(10060,false);return;}if(which==3&&(usePermit||scopedPermit)&&streamStage){teardown();streamFinish(6);return;}int code=currentCode();finish(code,code>0?0:10060);return;}
 if(phase==1){
    socketStage[which]=4;struct Set{U count,s[1];};Set good={1,{sock}},bad={1,{sock}};int tv[2]={0,0};
    int n=api.select(0,0,&good,&bad,tv);
    if(n<0){finish(0,fault());return;}if(!n)return;
    int e=0,k=4;if(api.state(sock,0xffff,0x1007,&e,&k)||e||!good.count){finish(0,e?e:fault());return;}connected();
 }
 if(phase==2){socketStage[which]=5;int n=api.send(sock,request+offset,length-offset,0);if(n>0){offset+=(U)n;if(offset==length)phase=3;}else if(!n||fault()!=10035){if(which==3&&(usePermit||scopedPermit)&&streamStage){teardown();streamFinish(7);return;}finish(0,n?fault():0);return;}}
 if(phase==3){
    socketStage[which]=6;char *buf=which==4?fileResponse:response;U cap=which==4?sizeof fileResponse:sizeof response;int n=api.recv(sock,buf+received,cap-received,0);
    if(n>0){
        received+=(U)n;int code=currentCode();
        if(which==4){Span data={fileResponse,received};Span body=bodyOf(data);Span len=header(data,"Content-Length:");int total=len.p?number(len):-1;if(code<0||(code>0&&code!=200)){finishFiles(0,true);return;}if(body.p&&total>=0&&body.n>=(U)total){finishFiles(0,true);return;}if(received==cap){finishFiles(0,false);return;}return;}
        if(which!=3||!streamStage)fingerprint();
        if(which==3&&(usePermit||scopedPermit)){inspectStream();return;}
        if(code<0 || (code>0&&(which<2 || (xmlMatch&&which==2) || (sdpMatch&&which==3))) || received==sizeof response){finish(code?code:-1,0);return;}
    } else if(!n||fault()!=10035){if(which==4){finishFiles(n?fault():0,!n);return;}if(which==3&&(usePermit||scopedPermit)&&streamStage){streamFinish(7);return;}int code=currentCode();finish(code?code:received?-1:0,n?fault():0);}
 }
}
}
