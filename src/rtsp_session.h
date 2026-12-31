/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "protocol.h"
namespace cam {
inline U strLength(const char *p){U n=0;while(p[n])++n;return n;}
struct Span {const char *p; U n;};
inline char lower(char c){return c>='A'&&c<='Z'?c+32:c;}
inline bool starts(Span s,const char *p,bool fold=false){
 U i=0;for(;p[i];++i)if(i>=s.n||(fold?lower(s.p[i])!=lower(p[i]):s.p[i]!=p[i]))return false;return true;
}
inline Span trim(Span s){while(s.n&&(s.p[0]==' '||s.p[0]=='\t')){++s.p;--s.n;}while(s.n&&(s.p[s.n-1]=='\r'||s.p[s.n-1]==' '||s.p[s.n-1]=='\t'))--s.n;return s;}
inline Span line(Span &s){U i=0;while(i<s.n&&s.p[i]!='\n')++i;Span r={s.p,i};U skip=i+(i<s.n?1:0);s.p+=skip;s.n-=skip;return trim(r);}
inline Span cut(Span s,U n){return n<=s.n?Span{s.p+n,s.n-n}:Span{0,0};}
inline Span header(Span s,const char *key){
 while(s.n){Span a=line(s);if(!a.n)break;if(starts(a,key,true)){U n=0;while(key[n])++n;return trim(cut(a,n));}}return {0,0};
}
inline int number(Span s){if(!s.n)return -1;int v=0;for(U i=0;i<s.n;i++){if(s.p[i]<'0'||s.p[i]>'9'||v>(2147483647-(s.p[i]-'0'))/10)return -1;v=v*10+s.p[i]-'0';}return v;}
// Complete RTSP message length; 0 means more bytes, -1 malformed/oversize.
inline int messageLength(const char *p,U n,U cap){
 for(U i=0;i+3<n;i++)if(p[i]=='\r'&&p[i+1]=='\n'&&p[i+2]=='\r'&&p[i+3]=='\n'){
  U head=i+4;Span len=header({p,head},"Content-Length:");int body=len.p?number(len):0;
  if(body<0||head>cap||(U)body>cap-head)return -1;return n>=head+(U)body?(int)(head+body):0;
 }return n>=cap?-1:0;
}
inline Span bodyOf(Span s){for(U i=0;i+3<s.n;i++)if(s.p[i]=='\r'&&s.p[i+1]=='\n'&&s.p[i+2]=='\r'&&s.p[i+3]=='\n')return cut(s,i+4);return {0,0};}
inline bool tokenCopy(Span s,char *out,U cap,bool path){
 if(!s.n||s.n>=cap)return false;for(U i=0;i<s.n;i++){char c=s.p[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||(path&&(c=='/'||c==':'||c=='='||c=='?'||c=='&'||c=='%'))))return false;out[i]=c;}out[s.n]=0;return true;
}
inline bool cameraUri(Span s){return starts(s,"rtsp://192.168.1.254/")||starts(s,"rtsp://192.168.1.254:554/");}
inline bool sameText(const char *a,const char *b){return strLength(a)==strLength(b)&&starts({a,strLength(a)},b);}
inline bool resolveControl(const char *base,Span value,char *out,U cap){
 if(!value.n)return false;
 if(cameraUri(value))return tokenCopy(value,out,cap,true);
 if(starts(value,"rtsp:",true)||starts(value,"//")||starts(value,"*"))return false;
 const char *prefix=value.p[0]=='/'?"rtsp://192.168.1.254:554":base;
 if(value.p[0]!='/'&&!cameraUri({base,strLength(base)}))return false;
 U n=strLength(prefix);bool slash=value.p[0]!='/'&&prefix[n-1]!='/';
 if(n+(slash?1:0)+value.n>=cap)return false;
 for(U i=0;i<n;i++)out[i]=prefix[i];
 if(slash)out[n++]='/';
 return tokenCopy(value,out+n,cap-n,true);
}
inline bool sessionControl(Span s,Span &control){
 while(s.n){Span a=line(s);if(starts(a,"m="))break;if(starts(a,"a=control:")){control=trim(cut(a,10));return control.n>0;}}
 return false;
}
inline U playTargets(Span s,const char *base,const char *setup,char (&out)[3][200]){
 U n=0;Span ctl={0,0};char candidate[200];
 auto add=[&](const char *v){
  if(!cameraUri({v,strLength(v)}))return;
  for(U i=0;i<n;i++)if(sameText(out[i],v))return;
  if(n<3&&tokenCopy({v,strLength(v)},out[n],200,true))++n;
 };
 if(sessionControl(s,ctl)){
  if(ctl.n==1&&ctl.p[0]=='*')add(base);
  else if(resolveControl(base,ctl,candidate,sizeof candidate))add(candidate);
 }
 add(setup);add(base);
 return n;
}
inline bool videoTrack(Span s,char *control,U cap,int &codec,int &pt){
 bool video=false;codec=0;pt=-1;control[0]=0;
 while(s.n){Span a=line(s);
  if(starts(a,"m=")){if(video)break;video=starts(a,"m=video ");if(video){Span rest=cut(a,8);for(int k=0;k<2;k++){U j=0;while(j<rest.n&&rest.p[j]!=' ')++j;rest=trim(cut(rest,j));}U j=0;while(j<rest.n&&rest.p[j]!=' ')++j;pt=number({rest.p,j});}}
  if(!video)continue;
  if(starts(a,"a=control:")){Span v=trim(cut(a,10));if(starts(v,"rtsp:")&&!cameraUri(v))return false;if(!tokenCopy(v,control,cap,true))return false;}
  if(starts(a,"a=rtpmap:")){Span v=cut(a,9);U j=0;while(j<v.n&&v.p[j]!=' ')++j;if(number({v.p,j})!=pt)continue;Span enc=trim(cut(v,j));codec=starts(enc,"H264/",true)?1:starts(enc,"H265/",true)?2:starts(enc,"JPEG/",true)?3:4;}
 }
 if(pt==26&&!codec)codec=3;
 return control[0]&&pt>=0&&pt<=127;
}
inline bool sessionId(Span s,char *out,U cap){s=header(s,"Session:");U i=0;while(i<s.n&&s.p[i]!=';')++i;return tokenCopy(trim({s.p,i}),out,cap,false);}
inline int interleavedPacket(const char *p,U n,int pt){
 if(n<4)return 0;if(p[0]!='$')return -1;U len=((U)(unsigned char)p[2]<<8)|(unsigned char)p[3];if(len>8192-4)return -1;if(n<4+len)return 0;
 if(p[1]==0&&len>12&&((unsigned char)p[4]>>6)==2&&((unsigned char)p[5]&127)==pt){
  U h=12+4*((unsigned char)p[4]&15);
  if(h<len&&((unsigned char)p[4]&16)){if(h+4>len)return (int)(4+len);U words=((U)(unsigned char)p[4+h+2]<<8)|(unsigned char)p[4+h+3];h+=4+4*words;}
  U pad=((unsigned char)p[4]&32)?(unsigned char)p[3+len]:0;
  if(h<len&&pad<len-h)return 1;
 }
 return (int)(4+len);
}
}
