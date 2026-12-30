/* SPDX-License-Identifier: GPL-3.0-or-later
 * Read-only Windows CE IP Helper inspection. All values are local to the IHU.
 * No route creation, binding, gateway changes, firewall or network probes.
 */
#pragma once
#include "protocol.h"
namespace routeinfo {
using cam::U;
inline U fromNetwork(U n){return ((n&255)<<24)|((n&0xff00)<<8)|((n>>8)&0xff00)|(n>>24);}
inline bool onSubnet(U ip,U mask,U target){return ip&&mask&&(ip&mask)==(target&mask);}
struct AddressRow {U address,index,mask,bcast,reasm;unsigned short unused1,unused2;};
static_assert(sizeof(AddressRow)==24,"CE MIB_IPADDRROW ABI");
struct BestRow {U dest,mask,policy,nextHop,index,type,proto,age,nextAs,metric1,metric2,metric3,metric4,metric5;};
static_assert(sizeof(BestRow)==56,"CE MIB_IPFORWARDROW ABI");
struct Interface {U ip,mask,index;};
inline int prefixLength(U mask){
 int n=0;while(mask&0x80000000u){++n;mask<<=1;}return mask?-1:n;
}
// Fallback: choose a matching direct/indirect row with the longest prefix,
// then lowest reported metric. This is a candidate, not OS route confirmation.
inline bool routeCandidate(const U *words,U bytes,U target,BestRow &out,U &count){
 count=0;if(bytes<4||words[0]>(bytes-4)/56)return false;count=words[0];
 bool found=false;int longest=-1;U metric=~0u;
 for(U i=0;i<count;i++){
  const U *p=words+1+14*i;U d=fromNetwork(p[0]),m=fromNetwork(p[1]);int bits=prefixLength(m);
  if(bits<0||(target&m)!=(d&m)||(p[5]!=3&&p[5]!=4))continue;
  if(found&&(bits<longest||(bits==longest&&p[9]>=metric)))continue;
  out={p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],p[10],p[11],p[12],p[13]};
  longest=bits;metric=p[9];found=true;
 }
 return found;
}
inline U readAddresses(const U* words,U bytes,Interface *out,U max,bool &valid){
 valid=false;if(bytes<4)return 0;U n=words[0];if(n>(bytes-4)/24)return 0;
 U count=0;for(U i=0;i<n&&count<max;i++){
    const U *row=words+1+6*i;
    U ip=fromNetwork(row[0]);if(!ip)continue;
    out[count++]={ip,fromNetwork(row[2]),row[1]};
 }
 valid=true;return count;
}
}
