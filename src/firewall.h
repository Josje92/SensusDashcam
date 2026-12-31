/* SPDX-License-Identifier: GPL-3.0-or-later
 * 32-bit IHU WFP layout adapted from aaayd/SPAppstore core/platform/firewall_ihu.c.
 * Only an explicitly requested, dynamic, app-and-camera-scoped diagnostic.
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
struct Blob { U size; unsigned char *data; };
static_assert(sizeof(Cond)==28 && sizeof(Filter)==152 && sizeof(Sublayer)==44 && sizeof(Session)==48 && sizeof(Blob)==8,"IHU WFP layout");
static_assert(__builtin_offsetof(Filter,weight)==72 && __builtin_offsetof(Filter,action)==88 && __builtin_offsetof(Filter,id)==136,"IHU WFP offsets");
static const Guid layer={0xc38d57d1,0x05a7,0x4c33,{0x90,0x4f,0x7f,0xbc,0xee,0xe6,0x0e,0x82}};
static const Guid protocol={0x3971ef2b,0x623e,0x4f9a,{0x8c,0xb1,0x6e,0x79,0xb8,0x06,0xb9,0xa7}};
static const Guid port={0xc35a604d,0xd22b,0x4e1a,{0x91,0xb4,0x68,0xf6,0x74,0xee,0x67,0x4b}};
static const Guid remote={0xb235ae9a,0x1d64,0x49b8,{0xa4,0x4c,0x5f,0xf3,0xd9,0x09,0x50,0x45}};
static const Guid app={0xd78e1e87,0x8644,0x4ea5,{0x94,0x37,0xd8,0x09,0xec,0xef,0xc9,0x71}};
static const Guid sublayer={0x6c9e628a,0xb1da,0x4981,{0x9b,0x27,0x44,0x41,0x53,0x48,0x43,0x41}};
static HANDLE lib,eng;
static U (*openEngine)(const wchar_t*,U,void*,const Session*,HANDLE*);
static U (*closeEngine)(HANDLE);
static U (*addSub)(HANDLE,const Sublayer*,void*);
static U (*addFilter)(HANDLE,const Filter*,void*,void*);
static U (*getFilter)(HANDLE,unsigned long long,Filter**);
static U (*appId)(const wchar_t*,Blob**);
static void (*freeMemory)(void**);
static U stage,code,verified,closeCode,runs,closeAt,apiMask,apiChecked;
static bool equal(const Guid& a,const Guid& b){return !memcmp(&a,&b,sizeof a);}
static bool sameBlob(const Blob *a,const Blob *b){return a&&b&&a->size&&a->size==b->size&&a->data&&b->data&&!memcmp(a->data,b->data,a->size);}
static bool verify(const Filter *f,const Blob *id,U p){
    if(!f || f->flags!=8 || f->action!=0x1002 || !equal(f->layer,layer) || !equal(f->sublayer,sublayer) || f->nconds!=4 || !f->conds)return false;
    U seen=0,ip=0,pr=0,po=0;bool own=false;
    for(U i=0;i<4;i++){
        const Cond &c=f->conds[i];if(c.match)return false;
        U bit=0;
        if(equal(c.field,protocol)&&c.value.type==1){bit=1;pr=c.value.v.u&255;}
        else if(equal(c.field,port)&&c.value.type==2){bit=2;po=c.value.v.u&65535;}
        else if(equal(c.field,remote)&&c.value.type==3){bit=4;ip=c.value.v.u;}
        else if(equal(c.field,app)&&c.value.type==12){bit=8;own=sameBlob((const Blob*)c.value.v.p,id);}
        else return false;
        if(seen&bit)return false;seen|=bit;
    }
    return seen==15 && po==p && fwscope::allowed(ip,po,pr,own);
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
    ++runs;stage=1;code=verified=closeCode=apiMask=apiChecked=0;
    if(!lib)lib=LoadLibraryW(L"fwpuclnt.dll");
    if(!lib)return fail(GetLastError());
    const struct {void **p; const wchar_t *n;} symbols[]={
        {(void**)&openEngine,L"FwpmEngineOpen0"},{(void**)&closeEngine,L"FwpmEngineClose0"},
        {(void**)&addSub,L"FwpmSubLayerAdd0"},{(void**)&addFilter,L"FwpmFilterAdd0"},
        {(void**)&getFilter,L"FwpmFilterGetById0"},{(void**)&appId,L"FwpmGetAppIdFromFileName0"},
        {(void**)&freeMemory,L"FwpmFreeMemory0"}};
    stage=2;
    // Inventory all exports before touching WFP; do not broaden the rule if any are absent.
    for(U i=0;i<sizeof symbols/sizeof *symbols;i++){
        const auto &s=symbols[i];
        if((*s.p=GetProcAddressW(lib,s.n)))apiMask|=1u<<i;
    }
    apiChecked=1;
    if(apiMask!=127)return fail(127);
    stage=3;wchar_t path[260];U n=GetModuleFileNameW(0,path,260);Blob *id=0;
    if(!n||n>=260)return fail(122);
    U r=appId(path,&id);if(r||!id||!id->size||!id->data){if(id)freeMemory((void**)&id);return fail(r?r:13);}
    stage=4;Session ses={};ses.name=ses.text=L"Sensus Dashcam diagnostic";ses.flags=1;ses.wait=1000;
    HANDLE h=0;r=openEngine(0,10,0,&ses,&h);
    if(r||!h){freeMemory((void**)&id);return fail(r?r:6);}
    eng=h;stage=5;
    Sublayer sub={};sub.key=sublayer;sub.name=sub.text=L"Sensus Dashcam diagnostic";sub.weight=65535;
    r=addSub(eng,&sub,0);
    if(!r){
        static const unsigned long long high=~0ull;
        for(U i=0;i<2&&!r;i++){
            U p=i?554:80;
            if(!fwscope::allowed(fwscope::camera,p,6,true)){r=13;break;}
            Cond c[4]={};
            c[0].field=protocol;c[0].value.type=1;c[0].value.v.u=6;
            c[1].field=port;c[1].value.type=2;c[1].value.v.u=p;
            c[2].field=remote;c[2].value.type=3;c[2].value.v.u=fwscope::camera;
            c[3].field=app;c[3].value.type=12;c[3].value.v.p=id;
            Filter f={};f.name=f.text=L"Sensus Dashcam: camera only";f.flags=8;f.layer=layer;f.sublayer=sublayer;
            f.weight.type=4;f.weight.v.p=&high;f.nconds=4;f.conds=c;f.action=0x1002;
            alignas(8) unsigned long long fid=0;
            stage=6+i*2;r=addFilter(eng,&f,0,&fid);if(r)break;
            stage=7+i*2;Filter *actual=0;r=getFilter(eng,fid,&actual);
            if(!r&&!verify(actual,id,p))r=13;
            if(actual)freeMemory((void**)&actual);
            if(!r)++verified;
        }
    }
    freeMemory((void**)&id);
    if(r)return fail(r);
    stage=10;return true;
}
}
