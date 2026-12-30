/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "route_info.h"
namespace routeinfo {
static Interface interfaces[12];static U count,runs,addressStatus=~0u,bestStatus=~0u,interfaceStatus=~0u,tableStatus=~0u,tableCount,routeFallback,selectedIndex,sameSubnet,expectedSource;
static U dest,mask,hop,type,metric,routeIndex;
static void capture(){
    ++runs;count=sameSubnet=expectedSource=selectedIndex=0;
    addressStatus=bestStatus=interfaceStatus=tableStatus=~0u;tableCount=routeFallback=0;dest=mask=hop=type=metric=routeIndex=0;
    HANDLE h=LoadLibraryW(L"iphlpapi.dll");if(!h)return;
    auto addresses=(U(*)(void*,U*,int))GetProcAddressW(h,L"GetIpAddrTable");
    auto best=(U(*)(U,U,void*))GetProcAddressW(h,L"GetBestRoute");
    auto iface=(U(*)(U,U*))GetProcAddressW(h,L"GetBestInterface");
    auto table=(U(*)(void*,U*,int))GetProcAddressW(h,L"GetIpForwardTable");
    const U target=0xc0a801feu;
    if(addresses){
        alignas(8) static U data[4096];U bytes=sizeof data;
        memset(data,0,sizeof data);addressStatus=addresses(data,&bytes,0);
        if(!addressStatus&&bytes<=sizeof data){bool valid=false;count=readAddresses(data,bytes,interfaces,12,valid);if(!valid)addressStatus=13;}
        else if(!addressStatus)addressStatus=13;
    }
    if(best){
        alignas(8) U raw[32]={};bestStatus=best(fromNetwork(target),0,raw);
        if(!bestStatus){dest=fromNetwork(raw[0]);mask=fromNetwork(raw[1]);hop=fromNetwork(raw[3]);routeIndex=raw[4];type=raw[5];metric=raw[9];}
    }
    if(table){
        alignas(8) static U data[4096];U bytes=sizeof data;
        memset(data,0,sizeof data);tableStatus=table(data,&bytes,0);
        if(!tableStatus&&bytes<=sizeof data){
            BestRow row={};bool candidate=routeCandidate(data,bytes,target,row,tableCount);
            if(bestStatus&&candidate){routeFallback=1;dest=fromNetwork(row.dest);mask=fromNetwork(row.mask);hop=fromNetwork(row.nextHop);routeIndex=row.index;type=row.type;metric=row.metric1;}
        }else if(!tableStatus)tableStatus=13;
    }
    if(iface)interfaceStatus=iface(fromNetwork(target),&selectedIndex);
    for(U i=0;i<count;i++){const auto &a=interfaces[i];if(onSubnet(a.ip,a.mask,target))sameSubnet=1;if(a.index==routeIndex&&(!bestStatus||routeFallback)&&!expectedSource)expectedSource=a.ip;}
    FreeLibrary(h);
}
}
