/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "rtsp_session.h"
namespace cam {
constexpr U maxRecords=1024, recordPathSize=220;
struct Recording { char path[recordPathSize]; char name[recordPathSize]; };
inline bool safePath(Span in,Recording &r){
 if(in.n<5||lower(in.p[0])!='a'||in.p[1]!=':'||(in.p[2]!='\\'&&in.p[2]!='/')||in.n-2>=recordPathSize)return false;
 U w=0,last=0;
 for(U i=2;i<in.n;i++){
  char c=in.p[i];if(c=='\\')c='/';
  if(c=='/'){if(i!=2&&(w==last||(w-last==1&&r.path[last]=='.')||(w-last==2&&r.path[last]=='.'&&r.path[last+1]=='.')))return false;last=w+1;}
  else if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'))return false;
  r.path[w++]=c;
 }
 r.path[w]=0;
 if(w-last<4)return false;
 Span ext={r.path+w-4,4},ts={r.path+w-3,3};
 if(!starts(ext,".mp4",true)&&!starts(ext,".mov",true)&&!starts(ext,".avi",true)&&!starts(ts,".ts",true))return false;
 for(U i=last;i<=w;i++)r.name[i-last]=r.path[i];
 return true;
}
inline int find(Span s,const char *p){U n=strLength(p);if(n>s.n)return -1;for(U i=0;i<=s.n-n;i++)if(starts(cut(s,i),p))return (int)i;return -1;}
// Filename starts with YYYYMMDDhhmmss on Mangoal. Sort numeric timestamps newest first.
inline bool dated(const char *n){for(unsigned i=0;i<14;i++){if(n[i]<'0'||n[i]>'9')return false;}return true;}
inline bool newer(const Recording &a,const Recording &b){
 bool x=dated(a.name),y=dated(b.name);if(x!=y)return x;
 if(x){for(unsigned i=0;i<14;i++)if(a.name[i]!=b.name[i])return a.name[i]>b.name[i];}
 return false;
}
inline void sortRecordings(Recording *r,U n){
 for(U i=0;i<n;++i){U best=i;for(U j=i+1;j<n;++j)if(newer(r[j],r[best]))best=j;if(best!=i){Recording tmp=r[i];r[i]=r[best];r[best]=tmp;}}
}
// Extract only complete FPATH nodes; no mode switches or untrusted URLs.
inline U parseRecordings(Span body,Recording *records,U cap){
 U n=0;
 while(n<cap){
  int at=find(body,"<FPATH>");if(at<0)break;body=cut(body,(U)at+7);
  int end=find(body,"</FPATH>");if(end<0)break;
  if(safePath(trim({body.p,(U)end}),records[n])){
   bool duplicate=false;for(U i=0;i<n;i++)if(strLength(records[i].path)==strLength(records[n].path)&&starts({records[i].path,strLength(records[i].path)},records[n].path))duplicate=true;
   if(!duplicate)++n;
  }
  body=cut(body,(U)end+8);
 }
 return n;
}
}
