/* SPDX-License-Identifier: GPL-3.0-or-later
 * QVICIFHUInfo callback ABI adapted from aaayd Plex and SensusAndroidAutoPlus.
 * Unknown/expired state never authorizes a picture.
 */
#pragma once
namespace vehicle {
static volatile unsigned seq=0,stamp=0,attempts=0,otherCount=0,goneCount=0;
static volatile int level=-1,restricted=-1,registered=0,lastSlot=-1,workerState=0,stopWorker=0;
static unsigned events(){return __atomic_load_n(&seq,__ATOMIC_ACQUIRE)/2;}
static int age(){if(!events())return -1;unsigned elapsed=GetTickCount()-__atomic_load_n(&stamp,__ATOMIC_ACQUIRE);return elapsed>2147483647u?2147483647:(int)elapsed;}
template<int slot> static void other(void*,int,int){
 __atomic_store_n(&lastSlot,slot,__ATOMIC_RELEASE);__atomic_add_fetch(&otherCount,1,__ATOMIC_RELAXED);
}
static void gone(void*){
 __atomic_store_n(&restricted,-1,__ATOMIC_RELEASE);__atomic_store_n(&lastSlot,0,__ATOMIC_RELEASE);__atomic_add_fetch(&goneCount,1,__ATOMIC_RELAXED);
}
static void speed(void*,int l,int r){
 __atomic_add_fetch(&seq,1,__ATOMIC_ACQ_REL);
 __atomic_store_n(&level,l,__ATOMIC_RELAXED);__atomic_store_n(&restricted,(r&255)?1:0,__ATOMIC_RELAXED);__atomic_store_n(&stamp,GetTickCount(),__ATOMIC_RELAXED);
 __atomic_store_n(&lastSlot,2,__ATOMIC_RELEASE);
 __atomic_add_fetch(&seq,1,__ATOMIC_RELEASE);
}
#define OTHER(i) (void*)other<i>
static void *const callbacks[20]={(void*)gone,OTHER(1),(void*)speed,OTHER(3),OTHER(4),OTHER(5),OTHER(6),OTHER(7),OTHER(8),OTHER(9),OTHER(10),OTHER(11),OTHER(12),OTHER(13),OTHER(14),OTHER(15),OTHER(16),OTHER(17),OTHER(18),OTHER(19)};
#undef OTHER
static const void *const listener[1]={callbacks};
static DWORD work(void*){
 __atomic_store_n(&workerState,1,__ATOMIC_RELEASE);
 Sleep(1000);
 HANDLE dll=0;
 while(!__atomic_load_n(&stopWorker,__ATOMIC_ACQUIRE)){
  if(__atomic_load_n(&registered,__ATOMIC_ACQUIRE)!=1){
   __atomic_add_fetch(&attempts,1,__ATOMIC_RELAXED);
   if(!dll)dll=LoadLibraryW(L"QtVictoriaIF.dll");
   auto info=dll?(void*(*)())GetProcAddressW(dll,L"?GetInstance@QVICIFHUInfo@@SAPAV1@XZ"):0;
   auto listen=dll?(unsigned char(*)(void*,const void*))GetProcAddressW(dll,L"?AddEventCallback@QVICIFHUInfo@@QAA_NPBVAbstractQVICIFHUInfoCallBack@@@Z"):0;
   void *hu=info?info():0;
   __atomic_store_n(&registered,hu&&listen&&(listen(hu,listener)&255)?1:-1,__ATOMIC_RELEASE);
  }
  Sleep(3000);
 }
 __atomic_store_n(&workerState,2,__ATOMIC_RELEASE);return 0;
}
static void start(){
 HANDLE h=CreateThread(0,0,work,0,0,0);
 if(h)CloseHandle(h);else __atomic_store_n(&workerState,-1,__ATOMIC_RELEASE);
}
static void stop(){__atomic_store_n(&stopWorker,1,__ATOMIC_RELEASE);}
static int state(){
 if(__atomic_load_n(&registered,__ATOMIC_ACQUIRE)!=1)return -1;
 unsigned a=__atomic_load_n(&seq,__ATOMIC_ACQUIRE);
 if(a&1)return -1;
 int l=__atomic_load_n(&level,__ATOMIC_RELAXED),r=__atomic_load_n(&restricted,__ATOMIC_ACQUIRE);unsigned t=__atomic_load_n(&stamp,__ATOMIC_RELAXED);
 __atomic_thread_fence(__ATOMIC_ACQUIRE);
 if(a!=__atomic_load_n(&seq,__ATOMIC_ACQUIRE)||!a||l<0||r<0)return -1;
 if(l!=0||r!=0)return 0;
 return GetTickCount()-t<15000?1:-1;
}
}
