/* SPDX-License-Identifier: GPL-3.0-or-later
 * 32-bit IHU WFP layout adapted from aaayd/SPAppstore core/platform/firewall_ihu.c.
 * Only an explicitly requested, dynamic, camera-destination-scoped diagnostic (all IHU apps while active).
 */
#pragma once
#include "firewall_scope.h"
namespace fw {
typedef unsigned U;
struct Guid { U a; unsigned short b,c; unsigned char d[8]; };
struct Value { U type; union { U u; const void *p; } v; };
struct Cond { Guid field; U match; Value value; };
struct Filter { Guid key; const wchar_t *name,*text; U flags; const void *provider; U blob[2]; Guid layer,sublayer; Value weight; U nconds; Cond *conds; U action; Guid callout; U pad; U context[4]; void *reserved; U pad2,id[2]; Value effective; };
struct Sublayer { Guid key; const wchar_t *name,*text; U flags; const void *provider; U blob[2]; unsigned short weight,pad; };
struct Session { Guid key; const wchar_t *name,*text; U flags,wait,pid; const void *sid; const wchar_t *user; int kernel; };
static_assert(sizeof(Cond)==28 && sizeof(Filter)==152 && sizeof(Sublayer)==44 && sizeof(Session)==48,"IHU WFP layout");
static_assert(__builtin_offsetof(Filter,weight)==72 && __builtin_offsetof(Filter,action)==88 && __builtin_offsetof(Filter,id)==136,"IHU WFP offsets");
static const Guid layer={0xc38d57d1,0x05a7,0x4c33,{0x90,0x4f,0x7f,0xbc,0xee,0xe6,0x0e,0x82}};
static const Guid protocol={0x3971ef2b,0x623e,0x4f9a,{0x8c,0xb1,0x6e,0x79,0xb8,0x06,0xb9,0xa7}};
static const Guid port={0xc35a604d,0xd22b,0x4e1a,{0x91,0xb4,0x68,0xf6,0x74,0xee,0x67,0x4b}};
static const Guid remote={0xb235ae9a,0x1d64,0x49b8,{0xa4,0x4c,0x5f,0xf3,0xd9,0x09,0x50,0x45}};
static const Guid sublayer={0x6c9e628a,0xb1da,0x4981,{0x9b,0x27,0x44,0x41,0x53,0x48,0x43,0x41}};
static HANDLE lib,eng;
static U (*openEngine)(const wchar_t*,U,void*,const Session*,HANDLE*);
static U (*closeEngine)(HANDLE);
static U (*addSub)(HANDLE,const Sublayer*,void*);
static U (*addFilter)(HANDLE,const Filter*,void*,void*);
static U (*getFilter)(HANDLE,unsigned long long,Filter**);
static U (*getFilterByKey)(HANDLE,const Guid*,Filter**);
static void *optionalAppId;
static void (*freeMemory)(void**);
static U stage,code,verified,closeCode,runs,closeAt,apiMask,apiChecked,readbackMethod,keyCode,idCode,added,filterIdLow,filterIdHigh;
static bool equal(const Guid& a,const Guid& b){return !memcmp(&a,&b,sizeof a);}
static bool verify(const Filter *f,U p,const Guid& key){
    if(!f || !equal(f->key,key) || f->flags!=8 || f->action!=0x1002 || !equal(f->layer,layer) || !equal(f->sublayer,sublayer) || f->nconds!=3 || !f->conds)return false;
    U seen=0,ip=0,pr=0,po=0;
    for(U i=0;i<3;i++){
        const Cond &c=f->conds[i];if(c.match)return false;
        U bit=0;
        if(equal(c.field,protocol)&&c.value.type==1){bit=1;pr=c.value.v.u&255;}
        else if(equal(c.field,port)&&c.value.type==2){bit=2;po=c.value.v.u&65535;}
        else if(equal(c.field,remote)&&c.value.type==3){bit=4;ip=c.value.v.u;}
        else return false;
        if(seen&bit)return false;seen|=bit;
    }
    return seen==7 && po==p && fwscope::allowed(ip,po,pr);
}
static bool close(){
    if(!eng)return true;
    closeAt=GetTickCount();closeCode=closeEngine(eng);
    if(!closeCode){eng=0;return true;}return false;
}
static void cleanup(){if(eng&&GetTickCount()-closeAt>=1000)close();}
static bool fail(U e){code=e;close();return false;}
static bool start(){
    if(eng)return false;
    ++runs;stage=1;code=verified=closeCode=apiMask=apiChecked=readbackMethod=keyCode=idCode=added=filterIdLow=filterIdHigh=0;
    if(!lib)lib=LoadLibraryW(L"fwpuclnt.dll");
    if(!lib)return fail(GetLastError());
    const struct {void **p; const wchar_t *n;} symbols[]={
        {(void**)&openEngine,L"FwpmEngineOpen0"},{(void**)&closeEngine,L"FwpmEngineClose0"},
        {(void**)&addSub,L"FwpmSubLayerAdd0"},{(void**)&addFilter,L"FwpmFilterAdd0"},
        {(void**)&getFilter,L"FwpmFilterGetById0"},{&optionalAppId,L"FwpmGetAppIdFromFileName0"},
        {(void**)&freeMemory,L"FwpmFreeMemory0"},{(void**)&getFilterByKey,L"FwpmFilterGetByKey0"}};
    stage=2;
    // Inventory all exports. App identity is optional in this explicitly destination-only test.
    // Core calls, memory release, and at least one readback API are mandatory.
    for(U i=0;i<sizeof symbols/sizeof *symbols;i++){
        const auto &s=symbols[i];
        if((*s.p=GetProcAddressW(lib,s.n)))apiMask|=1u<<i;
    }
    apiChecked=1;
    if((apiMask&79u)!=79u || !(apiMask&144u))return fail(127);
    stage=4;Session ses={};ses.name=ses.text=L"Sensus Dashcam destination test";ses.flags=1;ses.wait=1000;
    HANDLE h=0;U r=openEngine(0,10,0,&ses,&h);
    if(r||!h)return fail(r?r:6);
    eng=h;stage=5;
    Sublayer sub={};sub.key=sublayer;sub.name=sub.text=L"Sensus Dashcam diagnostic";sub.weight=65535;
    r=addSub(eng,&sub,0);
    if(!r){
        static const unsigned long long high=~0ull;
        for(U i=0;i<2&&!r;i++){
            U p=i?554:80;
            if(!fwscope::allowed(fwscope::camera,p,6)){r=13;break;}
            Cond c[3]={};
            c[0].field=protocol;c[0].value.type=1;c[0].value.v.u=6;
            c[1].field=port;c[1].value.type=2;c[1].value.v.u=p;
            c[2].field=remote;c[2].value.type=3;c[2].value.v.u=fwscope::camera;
            Filter f={};f.key={0x1b2f3c90u+i,0x844a,0x4ea2,{0xa1,0x77,0x44,0x41,0x53,0x48,0x43,0x41}};f.name=f.text=L"Sensus Dashcam: camera only";f.flags=8;f.layer=layer;f.sublayer=sublayer;
            f.weight.type=4;f.weight.v.p=&high;f.nconds=3;f.conds=c;f.action=0x1002;
            alignas(8) unsigned long long fid=0;
            stage=6+i*2;r=addFilter(eng,&f,0,&fid);if(r)break;
            ++added;filterIdLow=(U)fid;filterIdHigh=(U)(fid>>32);
            stage=7+i*2;Filter *actual=0;keyCode=idCode=0;
            // Prefer a pointer-only GUID lookup (avoids a 64-bit by-value parameter on CE).
            // If that lookup fails, try the documented ID API, never skip verification.
            if(getFilterByKey){readbackMethod=1;r=keyCode=getFilterByKey(eng,&f.key,&actual);}
            else r=127;
            if(r&&getFilter){if(actual)freeMemory((void**)&actual);actual=0;readbackMethod=2;r=idCode=getFilter(eng,fid,&actual);}
            if(!r&&!verify(actual,p,f.key))r=13;
            if(actual)freeMemory((void**)&actual);
            if(!r)++verified;
        }
    }
    if(r)return fail(r);
    stage=10;return true;
}
}
