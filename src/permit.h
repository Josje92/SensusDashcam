/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native Sensus network registration sequence documented in SPAppstore/docs/internet.md.
 * No WFP rules, route changes, credentials or other persistent state. */
#pragma once
namespace permit {
struct Str { const char *p; unsigned n; };
struct Callback { void *const *vtable; volatile int got,status; };
static void unused(Callback*){}
static void answer(Callback *c,int status,const void*,unsigned){
    // Keep a refusal latched until the registration is released; a later grant cannot hide it.
    if(__atomic_load_n(&c->got,__ATOMIC_ACQUIRE)&&__atomic_load_n(&c->status,__ATOMIC_ACQUIRE)!=0)return;
    __atomic_store_n(&c->status,status,__ATOMIC_RELEASE);__atomic_store_n(&c->got,1,__ATOMIC_RELEASE);
}
static void *const table[4]={(void*)unused,(void*)unused,(void*)answer,(void*)unused};
// Keep separate callback storage so late replies from a recently released registration cannot poison a new one.
static Callback callbacks[16];static Callback *cb;static unsigned serial;
static struct {
    void *(*instance)();
    int (*on)(void*,void*,unsigned short);
    int (*off)(void*);
    int (*connect)(void*,Str*,unsigned short,int,Str*);
    int (*control)(void*,int);
} api;
static HANDLE dll;static void *core;
static unsigned since;
static int stage,connection,control,callbackStatus,releaseStatus;
static bool held;
static void release(){
    if(core){
        if(held)api.control(core,1);
        releaseStatus=api.off(core)&255;
    }
    core=0;held=false;cb=0;
}
static bool load(){
    if(!dll)dll=LoadLibraryW(L"QtVictoriaIF.dll");
    if(!dll)return false;
    const struct {void **p; const wchar_t *n;} pairs[]={
      {(void**)&api.instance,L"?GetInstance@QVICIFStreamCore@@SAPAV1@XZ"},
      {(void**)&api.on,L"?SetOnEventCallback@QVICIFStreamCore@@QAA_NPAVAbstractQVICIFStreamCoreCallback@@G@Z"},
      {(void**)&api.off,L"?SetOffEventCallback@QVICIFStreamCore@@QAA_NXZ"},
      {(void**)&api.connect,L"?RequestStreamConnection@QVICIFStreamCore@@QBA?AW4QVICIF_RES_TYPE@1@UQVICIF_Common_String@@GW4QVICIF_STREAM_TYPE@1@0@Z"},
      {(void**)&api.control,L"?RequestStreamControl@QVICIFStreamCore@@QBA?AW4QVICIF_RES_TYPE@1@W4QVICIF_CONTROL_TYPE@1@@Z"}};
    for(auto &x:pairs)if(!(*x.p=GetProcAddressW(dll,x.n)))return false;
    return true;
}
static int start(bool rtsp){
    release(); connection=control=callbackStatus=releaseStatus=-999;
    if(!load())return stage=-2;
    core=api.instance();if(!core)return stage=-3;
    cb=&callbacks[serial++%16];cb->vtable=table;__atomic_store_n(&cb->status,0,__ATOMIC_RELEASE);__atomic_store_n(&cb->got,0,__ATOMIC_RELEASE);
    if(!(api.on(core,cb,100)&255)){core=0;cb=0;return stage=-4;}
    // Register the exact destination; URLs are static and remain valid until release.
    static const char http[]="http://192.168.1.254:80/";
    static const char stream[]="rtsp://192.168.1.254:554/";
    Str url=rtsp?Str{stream,sizeof stream-1}:Str{http,sizeof http-1},empty={"",0};
    connection=api.connect(core,&url,1,0,&empty);
    if(connection!=1){release();return stage=-5;}
    held=true;
    control=api.control(core,0);
    if(control!=1){release();return stage=-6;}
    since=GetTickCount();return stage=3;
}
static int poll(){
    if(stage<1||!held||!cb)return stage;
    if(__atomic_load_n(&cb->got,__ATOMIC_ACQUIRE)){
        callbackStatus=__atomic_load_n(&cb->status,__ATOMIC_ACQUIRE);
        if(callbackStatus==0)return stage=1;
        release();return stage=-7;
    }
    if(GetTickCount()-since>=3500)return stage=2;
    return stage=3;
}
}
