/* SPDX-License-Identifier: GPL-3.0-or-later
 * Read-only Novatek file thumbnail request: <validated recording path>?custom=1&cmd=4001.
 * Based on observed protocol in lanseria/open-nova-dash, never switches recording mode.
 */
#pragma once
namespace thumb {
using cam::U;
static volatile U running=0,cancelled=0,ready=0,found=0,tried=0,result=0,lastHttp=0;
static U first,last,index,uriLen;static wchar_t uri[180000];static char response[131072],request[420];
static U begun,sock=cam::none;
static bool busy(){return __atomic_load_n(&running,__ATOMIC_ACQUIRE)!=0;}
static bool stop(){return __atomic_load_n(&cancelled,__ATOMIC_ACQUIRE)!=0;}
static void cancel(){__atomic_store_n(&cancelled,1,__ATOMIC_RELEASE);}
static bool timed(U now){return stop()||GetTickCount()-now>=2200||GetTickCount()-begun>=30000;}
static void closeSocket(){if(sock!=cam::none){cam::api.close(sock);sock=cam::none;}}
static bool connect(U t){
 sock=cam::api.open(2,1,6);if(sock==cam::none)return false;U on=1;if(cam::api.control(sock,(long)0x8004667e,&on))return false;
 cam::Address dst=cam::address(cam::mangoalIp,80);if(cam::api.connect(sock,dst.b,16)==0)return true;
 U e=cam::fault();if(e!=10035&&e!=10036&&e!=10037)return false;
 while(!timed(t)){struct Set{U count,s[1];};Set good={1,{sock}},bad={1,{sock}};int tv[2]={0,0};int k=cam::api.select(0,0,&good,&bad,tv);if(k<0)return false;if(k){int x=0,l=4;return !cam::api.state(sock,0xffff,0x1007,&x,&l)&&!x&&good.count;}Sleep(3);}return false;
}
static U jpegSize(const unsigned char*p,U n){
 if(n<4||p[0]!=255||p[1]!=216)return 0;bool sizeOk=false;
 for(U i=2;i+4<=n;){if(p[i++]!=255)return 0;while(i<n&&p[i]==255)++i;if(i>=n)return 0;U m=p[i++];if(m==218){if(!sizeOk)return 0;for(U j=i;j+1<n;++j)if(p[j]==255&&p[j+1]==217)return j+2;return 0;}if(m==217||m==0||i+2>n)return 0;U k=(U)p[i]*256+p[i+1];if(k<2||k>n-i)return 0;
  if((m>=192&&m<=195)||(m>=197&&m<=199)||(m>=201&&m<=203)||(m>=205&&m<=207)){if(k<8)return 0;U h=(U)p[i+3]*256+p[i+4],w=(U)p[i+5]*256+p[i+6];sizeOk=w>0&&h>0&&w<=1024&&h<=1024;}
  i+=k;
 }return 0;
}
static bool encode(const unsigned char*p,U n){
 if(n>96000)return false;const char *base="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/",*head="data:image/jpeg;base64,";U at=0;while(*head)uri[at++]=*head++;
 for(U i=0;i<n;i+=3){U v=(U)p[i]<<16|(i+1<n?(U)p[i+1]<<8:0)|(i+2<n?p[i+2]:0);uri[at++]=base[v>>18];uri[at++]=base[(v>>12)&63];uri[at++]=i+1<n?base[(v>>6)&63]:'=';uri[at++]=i+2<n?base[v&63]:'=';}
 uri[at]=0;uriLen=at;return true;
}
static bool fetch(U i,bool preview=false){
 U t=GetTickCount();lastHttp=0;if(!connect(t))return false;U at=0;auto add=[&](const char *p){while(*p&&at<sizeof request-1)request[at++]=*p++;request[at]=0;};
 add("GET ");add(cam::records[i].path);add(preview?"?custom=1&cmd=4002":"?custom=1&cmd=4001");add(" HTTP/1.0\r\nHost: 192.168.1.254\r\nConnection: close\r\n\r\n");
 U sent=0;while(sent<at&&!timed(t)){int n=cam::api.send(sock,request+sent,at-sent,0);if(n>0)sent+=(U)n;else if(n<0&&cam::fault()==10035)Sleep(2);else return false;}if(sent!=at)return false;
 U used=0;while(!timed(t)&&used<sizeof response){int n=cam::api.recv(sock,response+used,sizeof response-used,0);if(n>0)used+=(U)n;else if(n<0&&cam::fault()!=10035)return false;
  cam::Span body=cam::bodyOf({response,used});
  if(body.p){lastHttp=cam::status(response,used,false);if(lastHttp!=200)return false;cam::Span len=cam::header({response,(U)(body.p-response)},"Content-Length:");int total=len.p?cam::number(len):-1;if(total>96000)return false;cam::Span enc=cam::header({response,(U)(body.p-response)},"Transfer-Encoding:");if(enc.p&&!cam::starts(enc,"identity",true))return false;
   if(body.n>=3&&((unsigned char)body.p[0]!=255||(unsigned char)body.p[1]!=216))return false;
   // Validate complete JPEG (SOF dimensions and EOI) before passing any data to Qt.
   if(n==0||total<0||body.n>=(U)total){U k=jpegSize((const unsigned char*)body.p,body.n);if(k&&encode((const unsigned char*)body.p,k))return true;if(n==0||(total>=0&&body.n>=(U)total))return false;}
   if(body.n>96000)return false;
  }else if(used>8192)return false;
  if(n==0)return false;if(n<0)Sleep(2);
 }return false;
}
static DWORD work(void*){
 begun=GetTickCount();U failures=0;
 if(cam::init()){
  for(U i=first;i<last&&!stop()&&GetTickCount()-begun<30000;++i){
   ++tried;bool ok=fetch(i);closeSocket();
   // Alternate documented read-only preview endpoint. Still reject non-JPEG bodies.
   if(!ok&&!stop()&&GetTickCount()-begun<30000){ok=fetch(i,true);closeSocket();}
   if(ok&&!stop()){
    index=i;++found;failures=0;__atomic_store_n(&ready,1,__ATOMIC_RELEASE);
    U t=GetTickCount();while(__atomic_load_n(&ready,__ATOMIC_ACQUIRE)&&!stop()&&GetTickCount()-t<1500)Sleep(5);
    if(__atomic_load_n(&ready,__ATOMIC_ACQUIRE))break;
   }else if(++failures>=2)break;
  }
  cam::api.cleanup();cam::initialized=false;
 }
 result=stop()?3:found?1:2;__atomic_store_n(&running,0,__ATOMIC_RELEASE);return 0;
}
static bool start(U a,U b){
 if(busy()||a>=b||b>cam::recordCount||cam::active())return false;
 first=a;last=b;found=tried=result=lastHttp=0;ready=0;cancelled=0;
 __atomic_store_n(&running,1,__ATOMIC_RELEASE);HANDLE h=CreateThread(0,0,work,0,0,0);if(!h){running=0;result=2;return false;}CloseHandle(h);return true;
}
}

