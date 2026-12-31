/* SPDX-License-Identifier: GPL-3.0-or-later
 * QVICIFHUInfo callback ABI adapted from aaayd Plex 1.0.1 view/car.c (GPL-3.0).
 * Unlike Plex's default, an unknown/expired state never authorizes a picture.
 */
#pragma once
namespace vehicle {
static volatile unsigned seq=0,stamp=0;
static volatile int level=-1,restricted=-1;
static int registered=0;
static unsigned attempts=0;
static unsigned events(){return __atomic_load_n(&seq,__ATOMIC_ACQUIRE)/2;}
static int age(){if(!events())return -1;unsigned elapsed=GetTickCount()-__atomic_load_n(&stamp,__ATOMIC_ACQUIRE);return elapsed>2147483647u?2147483647:(int)elapsed;}
static void unused(void*,int,int){}
static void gone(void*){__atomic_store_n(&restricted,-1,__ATOMIC_RELEASE);}
static void speed(void*,int l,int r){
 __atomic_add_fetch(&seq,1,__ATOMIC_ACQ_REL);
 level=l;restricted=(r&255)?1:0;stamp=GetTickCount();
 __atomic_add_fetch(&seq,1,__ATOMIC_RELEASE);
}
#define VEH_OTHER (void*)unused
static void *const callbacks[20]={(void*)gone,VEH_OTHER,(void*)speed,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER,VEH_OTHER};
#undef VEH_OTHER
static const void *const listener[1]={callbacks};
static void start(){
 if(registered==1)return;
 ++attempts;
 static HANDLE dll=0;if(!dll)dll=LoadLibraryW(L"QtVictoriaIF.dll");if(!dll){registered=-1;return;}
 auto info=(void*(*)())GetProcAddressW(dll,L"?GetInstance@QVICIFHUInfo@@SAPAV1@XZ");
 auto listen=(unsigned char(*)(void*,const void*))GetProcAddressW(dll,L"?AddEventCallback@QVICIFHUInfo@@QAA_NPBVAbstractQVICIFHUInfoCallBack@@@Z");
 void *hu=info?info():0;registered=hu&&listen&&(listen(hu,listener)&255)?1:-1;
}
static int state(){
 if(registered!=1)return -1;
 unsigned a=__atomic_load_n(&seq,__ATOMIC_ACQUIRE);
 if(a&1)return -1;
 int l=level,r=restricted;unsigned t=stamp;
 __atomic_thread_fence(__ATOMIC_ACQUIRE);
 if(a!=__atomic_load_n(&seq,__ATOMIC_ACQUIRE)||!a||l<0||r<0)return -1;
 if(l!=0||r!=0)return 0;
 // Only a recent positive message can permit the experimental picture.
 return GetTickCount()-t<15000?1:-1;
}
}
