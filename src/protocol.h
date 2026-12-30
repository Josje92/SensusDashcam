/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
namespace cam {
using U=unsigned;
inline bool privateIp(U ip) {
    return ip>>24==10 || ip>>16==0xc0a8 || (ip & 0xfff00000u)==0xac100000u;
}
inline bool parseIp(const char *s,U &out) {
    U ip=0,p=0;
    for(U i=0;i<4;i++){U n=0,v=0;while(p<16&&s[p]>='0'&&s[p]<='9'){if(++n>3)return false;v=v*10+(s[p++]-'0');}
        if(!n||v>255||p>=16||s[p++]!=(i<3?'.':0)) return false;
        ip=(ip<<8)|v;}
    out=ip;return true;
}
inline bool contains(const char *data,U n,const char *needle) {
    U m=0;while(needle[m])++m;
    if(m>n)return false;
    for(U i=0;i<=n-m;i++){U j=0;while(j<m&&data[i+j]==needle[j])++j;if(j==m)return true;}
    return false;
}
inline int status(const char *s,U n,bool rtsp) {
    const char *prefix=rtsp?"RTSP/1.0 ":"HTTP/1.";
    U len=rtsp?9:7;
    if(n<12)return 0;
    for(U i=0;i<len;i++)if(s[i]!=prefix[i])return -1;
    if(!rtsp && ((s[7]!='0'&&s[7]!='1')||s[8]!=' '))return -1;
    int v=0;for(U i=9;i<12;i++){if(s[i]<'0'||s[i]>'9')return -1;v=v*10+s[i]-'0';}
    return v>=100&&v<=599?v:-1;
}
}
