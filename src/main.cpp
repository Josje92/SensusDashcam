/* SPDX-License-Identifier: GPL-3.0-or-later
 * SensusDashcam diagnostic view; Qt/IVI host adapted from SensusCarPlay-Source. */
#include "qt51.h"
enum { SCREEN_W=768, SCREEN_H=1024 };
void operator delete(void *) noexcept {}
void operator delete(void *, unsigned int) noexcept {}
static wchar_t g_dir[260];
#include "camera.h"
#include "topology.h"
#include "car_state.h"
#include "native_media.h"
#include "thumbnail.h"
static QString text(const wchar_t *s) { return QString::fromWCharArray((const ushort_t *)s, (int)ihu_wcslen(s)); }

static struct {
  void (*construct)(void *);
  void (*will_done)(const void *, int);
  void (*did_done)(const void *, int);
  void (*full_screen)(const void *);
  void (*describe)(void *, void *name, void *spoken, void *icon, int slider, unsigned, unsigned, unsigned, int);
} ivi;
class SystemUi { public: Layout layout() const; };       /* only to get a method call that returns a struct */
typedef Layout (SystemUi::*LayoutFn)() const;
static LayoutFn ivi_layout;
static void *sysui;

static bool load_ivi()
{
  HANDLE dll = LoadLibraryW(L"IVIExtension.dll");
  if (!dll) { ihu_log(L"[host] IVIExtension.dll: error %u", GetLastError()); return false; }
  void *layout = 0;
  const struct { void **to; const wchar_t *name; } want[] = {
    { (void **)&ivi.construct, L"??0QIVIBuiltInSystemUI@@QAA@XZ" },
    { &layout, L"?getWidgetAttribute@QIVIBuiltInSystemUI@@QBA?AUSystemUI_LayoutInfo@@XZ" },
    { (void **)&ivi.will_done, L"?reportWillSetWidgetStateCompleted@QIVIBuiltInSystemUI@@QBAXW4PausingResult@1@@Z" },
    { (void **)&ivi.did_done, L"?reportDidSetWidgetStateCompleted@QIVIBuiltInSystemUI@@QBAXW4DrawingResult@1@@Z" },
    { (void **)&ivi.full_screen, L"?requestFullScreenView@QIVIBuiltInSystemUI@@QBAXXZ" },
    { (void **)&ivi.describe, L"?registerAppDescriptions@QIVIBuiltInSystemUI@@QAAXVQString@@00W4SliderType@1@III_N@Z" },
  };
  for (unsigned i = 0; i < sizeof want / sizeof *want; i++)
    if (!(*want[i].to = GetProcAddressW(dll, want[i].name))) { ihu_log(L"[host] IVIExtension.dll has no %s", want[i].name); return false; }
  static_assert(sizeof ivi_layout == sizeof layout, "a plain method pointer");
  memcpy(&ivi_layout, &layout, sizeof layout);
  sysui = ihu_alloc(1024);                               /* the real object is far smaller */
  ivi.construct(sysui);
  return true;
}

/* The collapsed tile shows a name and picture that the app gives. The unit would draw them over the open app too, so
 * there they are cleared. The called function takes over the three strings and frees them. */
static void describe(bool collapsed)
{
  wchar_t icon[300];
  void *s[3];
  wsprintfW(icon, L"%stile.png", g_dir);
  new (&s[0]) QString(text(collapsed ? L"Sensus Dashcam" : L""));
  new (&s[1]) QString(text(L""));
  new (&s[2]) QString(text(collapsed ? icon : L""));
  ivi.describe(sysui, &s[0], &s[1], &s[2], 0, 0, 0, 0, 0);
}
// Qt 5.1 metadata: last two slots take an int and no arguments respectively.
#define NAMES "TileShell\0onWill\0\0onDid\0onFrame\0onFull\0onProbe\0onDraw"
#define ENTRY(i, at, n) { -1, n, 0, 8 * 16 - i * 16 + at }
static const struct { QByteArrayData d[8]; char s[sizeof NAMES]; } tile_strings = {
  { ENTRY(0,0,9), ENTRY(1,10,6), ENTRY(2,17,0), ENTRY(3,18,5), ENTRY(4,24,7), ENTRY(5,32,6), ENTRY(6,39,7), ENTRY(7,47,6) }, NAMES };
static const unsigned tile_data[] = {
  7,0,0,0,6,14,0,0,0,0,0,0,0,0,
  1,0,44,2,0x0a, 3,0,45,2,0x0a, 4,0,46,2,0x0a, 5,0,47,2,0x0a,
  6,1,48,2,0x0a, 7,0,51,2,0x0a,
  43,43,43,43,43,2,2,43,0 };
static void tile_metacall(QObject *o, QMetaObject::Call c, int id, void **a);
extern const QMetaObject *const object_meta __asm__("__imp_?staticMetaObject@QObject@@2UQMetaObject@@B");
static QMetaObject tile_meta = { 0, &tile_strings, tile_data, tile_metacall, 0, 0 };

enum { COLLAPSED = 2, TILE = 3, FULL = 4 };              /* Layout.state */
class TileShell : public QObject {
public:
    explicit TileShell(QQuickView *v):QObject(0),view(v),last(),shown(false),described(0),settle(0) {}
    const QMetaObject *metaObject() const override { return &tile_meta; }
    int qt_metacall(QMetaObject::Call c,int id,void **a) override {
        id=QObject::qt_metacall(c,id,a);
        if(id>=0 && c==QMetaObject::InvokeMetaMethod) { if(id<6) tile_metacall(this,c,id,a); id-=6; }
        return id;
    }
    void onWill() { thumbWanted=false;stopThumb(); if(cam::scopedPermit)cam::stop(6); if(playPhase)stopPlayer(3); described=0; settle=15; ivi.will_done(sysui,1); }
    void onDid() { look(); ivi.did_done(sysui,0); settle=15; }
    void onFrame() {}
    void onFull() { if(sysui && last.state==TILE) ivi.full_screen(sysui); }
    void onProbe(int what) {
        ++ack; lastCommand=what;
        if(last.state!=FULL || !shown) { blocked=1;publish();return; }
        blocked=0;
        if(thumb::busy()||thumbWfp){if(what==0){thumbWanted=false;stopThumb();}else blocked=1;publish();return;}
        if(nm::busy()&&!playPhase){blocked=1;publish();return;}
        if(fw::eng&&!cam::active()&&!playPhase){blocked=1;fw::close();publish();return;}
        if(what==8 && !cam::active()&&!playPhase)cam::startScoped();
        if(what==9 && !cam::active()&&!playPhase)startPlayer(-1,true);
        if(what==19 && cam::recordCount&&!cam::active()&&!playPhase)startPlayer(0,true);
        if(what==2 && !cam::active() && !playPhase) cam::startKnown(true);
        if(what==3 && !cam::active() && !playPhase) cam::startKnown(false);
        if(what==0) {thumbWanted=false;if(playPhase)stopPlayer(1);else cam::stop(6);}
        if(what==4 && !cam::active()&&!playPhase)startPlayer(-1);
        if(what==20 && !cam::active()&&!playPhase&&manualEligible())startPlayer(-1,false,true);
        if(what==5 && !cam::active()&&!playPhase){thumbWanted=true;cam::startScoped(true);}
        if(what==21 && !cam::active()&&!playPhase&&shownRecords<cam::recordCount){unsigned a=shownRecords;shownRecords=cam::recordCount-a>24?a+24:cam::recordCount;startThumb(a,shownRecords);}
        if(what==6 && playPhase)stopPlayer(5);
        if(what>=1000&&what<1000+(int)shownRecords&&!cam::active()&&!playPhase)startPlayer(what-1000);
        if(what>=3000&&what<3000+(int)shownRecords&&!cam::active()&&!playPhase&&manualEligible())startPlayer(what-3000,false,true);
        if(what==1 && !cam::active()&&!playPhase) cam::survey();
        if(what==7 && !cam::active()&&!playPhase) routeinfo::capture();
        if(what>=10 && what<18 && !cam::active()&&!playPhase) cam::start((unsigned)(what-10));
        publish();
    }
    void begin() { look(); settle=20; vehicle::start(); startTimer(100,Qt::CoarseTimer); }
protected:
    void timerEvent(QTimerEvent *) override {
        look();
        if(playPhase){sampleMemory();tickPlayer();}
        if(cam::active()) {
            if(last.state!=FULL || !shown) cam::stop(6); else cam::tick();
        }
        if(last.state!=FULL||!shown){thumbWanted=false;stopThumb();}
        if(thumbWanted&&!cam::active()&&!playPhase&&!nm::busy()&&!thumb::busy()){thumbWanted=false;if(cam::recordCount)startThumb(0,cam::recordCount>24?24:cam::recordCount);}
        if(thumbWfp&&!thumb::busy()){fw::close();thumbWfp=false;}
        if(!playPhase&&!nm::busy())nm::cleanupClip();
        if(!cam::scopedPermit&&!playerWfp&&!thumbWfp)fw::cleanup();
        publish();
    }
private:
    void stopThumb(){if(thumb::busy())thumb::cancel();if(thumbWfp){fw::close();thumbWfp=false;}}
    void startThumb(unsigned first,unsigned last){
        if(thumb::busy()||nm::busy()||cam::active()||fw::eng||last<=first)return;
        // Limit decoded thumbnail cache to one loaded page.
        set("thumbClear",++thumbClear);if(!fw::start())return;
        thumbWfp=true;if(!thumb::start(first,last)){fw::close();thumbWfp=false;}
    }
    void publishThumb(){
        set("thumbBusy",thumb::busy()?1:0);set("thumbFound",thumb::found);set("thumbTried",thumb::tried);set("thumbResult",thumb::result);set("thumbHttp",thumb::lastHttp);
        if(!__atomic_load_n(&thumb::ready,__ATOMIC_ACQUIRE))return;
        if(last.state==FULL&&shown&&thumb::index<shownRecords){
            QObject *r=reinterpret_cast<QObject*>(view->rootObject());
            if(r){r->setProperty("thumbData",QVariant(QString::fromWCharArray((const ushort_t*)thumb::uri,(int)thumb::uriLen)));set("thumbIndex",thumb::index);set("thumbRevision",++thumbRevision);setString("thumbData","");}
        }
        __atomic_store_n(&thumb::ready,0,__ATOMIC_RELEASE);
    }
    // Native media owns the sockets/decoder on a worker; no Qt Multimedia networking.
    // Temporary, explicit stationary confirmation only if no vehicle status or disconnect event has ever arrived.
    bool manualEligible(){return vehicle::state()==-1&&vehicle::events()==0&&__atomic_load_n(&vehicle::goneCount,__ATOMIC_ACQUIRE)==0;}
    bool pictureAllowed(){return vehicle::state()==1||(playManual&&manualEligible());}
    void startPlayer(int n,bool test=false,bool manual=false){
        playManual=manual&&!test;
        playTest=test;set("playerTest",playTest?1:0);
        initialFree=minimumFree=0;set("freeKiB",-1);
        playerIndex=n;playPhase=1;playResult=0;playGrant=0;playSince=GetTickCount();
        setString("lastPlayerStatus","");setString("localClipPath","");setString("nativeFrame","");lastFrameGen=__atomic_load_n(&nd::frameGen,__ATOMIC_ACQUIRE);setString("playerBackend",test?"Preparing silent native test":"Waiting for vehicle status");
        char url[260];const char *base=n<0?"rtsp://192.168.1.254/novatek/sub":"http://192.168.1.254";
        unsigned i=0;while(base[i]){url[i]=base[i];++i;}
        if(n>=0){const char *p=cam::records[n].path;while(*p&&i<sizeof url-1)url[i++]=*p++;}
        url[i]=0;setString("mediaUrl",url);
    }
    void stopPlayer(int reason){
        // Clear all UI picture permission before closing the temporary destination session.
        set("pictureAllowed",0);set("playerPhase",0);setString("localClipPath","");setString("nativeFrame","");nd::stop();
        playPhase=0;playManual=false;playResult=reason;if(!nm::busy())nm::cleanupClip();if(playerWfp){fw::close();playerWfp=false;}playGrant=0;
    }
    // Windows CE MEMORYSTATUS uses eight 32-bit fields. Sample system-wide
    // free physical memory, including the time spent in the Qt player.
    unsigned initialFree=0, minimumFree=0;
    void sampleMemory(){
        typedef void (*MemoryFn)(unsigned *);
        static MemoryFn query=[]() -> MemoryFn {
            HANDLE core=LoadLibraryW(L"coredll.dll");
            return core?(MemoryFn)GetProcAddressW(core,L"GlobalMemoryStatus"):0;
        }();
        if(!query)return;
        unsigned status[8]={sizeof(status)};
        query(status);
        if(!status[2])return;
        unsigned available=status[3]/1024;
        if(!initialFree)initialFree=minimumFree=available;
        if(available<minimumFree)minimumFree=available;
        set("freeKiB",available);
        set("minFreeKiB",minimumFree);
        set("freeDropKiB",initialFree-minimumFree);
    }
    void tickPlayer(){
        int v=vehicle::state();
        if(last.state!=FULL||!shown||(!playTest&&v==0)){stopPlayer(3);return;}
        if(playPhase>=2&&!playTest&&!pictureAllowed()){stopPlayer(3);return;}
        if(GetTickCount()-playSince>=(playPhase>=2?15000u:20000u)){stopPlayer(playPhase==1?7:4);return;}
        if(playPhase==3)return;
        if(playPhase==2){
            if(!nm::busy()){
                if(__atomic_load_n(&nm::clipReady,__ATOMIC_ACQUIRE)){
                    // Native retrieval has finished; local player gets no network permission.
                    if(playerWfp){fw::close();playerWfp=false;}playGrant=0;
                    if(!playTest&&!pictureAllowed()){stopPlayer(3);return;}
                    wchar_t w[320];nm::clipPath(w);
                    QObject *r=reinterpret_cast<QObject*>(view->rootObject());
                    if(!r){stopPlayer(8);return;}
                    r->setProperty("localClipPath",QVariant(text(w)));
                    setString("playerBackend","Local HEVC MP4 · Qt Multimedia · keyframe preview");
                    playPhase=3; // same 15 s deadline; never restart the permission timer
                }else stopPlayer(8);
            }
            return;
        }
        if((!playTest&&!pictureAllowed())||playPhase!=1)return;
        if(!fw::start()){stopPlayer(6);return;}
        playerWfp=true;playGrant=1;
        if((!playTest&&!pictureAllowed())||last.state!=FULL||!shown){stopPlayer(3);return;}
        setString("playerBackend","Native camera stream");
        if(!nm::start(playerIndex)){stopPlayer(8);return;}
        playPhase=2;playSince=GetTickCount();
    }
    void publish() {
        if(routeRevision!=routeinfo::runs){routeRevision=routeinfo::runs;publishRoute();}
        set("gatewayCount",cam::count); set("adapterError",cam::adapterError); set("surveys",cam::surveys);
        set("nativeAck",ack);set("lastCommand",lastCommand);set("blocked",blocked);
        for(unsigned i=0;i<8;i++) {
            const char *names[]={"gateway0","gateway1","gateway2","gateway3","gateway4","gateway5","gateway6","gateway7"};
            set(names[i],(int)cam::gateways[i].ip);
        }
        set("phase",cam::phase);set("httpCode",cam::codes[0]);set("rtspCode",cam::codes[1]);
        set("httpError",cam::errors[0]);set("rtspError",cam::errors[1]);
        set("versionCode",cam::codes[2]);set("versionError",cam::errors[2]);
        set("describeCode",cam::codes[3]);set("describeError",cam::errors[3]);
        set("xmlMatch",cam::xmlMatch);set("sdpMatch",cam::sdpMatch);
        set("localIp",(int)cam::chosenLocal);set("targetIp",(int)cam::testedTarget);
        set("tcpMask",cam::tcp[0]+2*cam::tcp[1]+4*cam::tcp[2]+8*cam::tcp[3]+16*cam::tcp[4]);
        set("step",cam::which);
        set("registered",cam::usePermit);set("scopedTest",cam::lastScoped);set("fwRuns",fw::runs);set("fwStage",fw::stage);set("fwCode",fw::code);set("fwVerified",fw::verified);set("fwActive",fw::eng?1:0);set("fwCloseCode",fw::closeCode);set("fwApiMask",fw::apiMask);set("fwApiChecked",fw::apiChecked);set("fwReadbackMethod",fw::readbackMethod);set("fwKeyCode",fw::keyCode);set("fwIdCode",fw::idCode);set("fwAdded",fw::added);set("fwIdLow",fw::filterIdLow);set("fwIdHigh",fw::filterIdHigh);
        const char *g[]={"grant0","grant1","grant2","grant3"};
        const char *d[]={"detail0","detail1","detail2","detail3"};
        const char *s[]={"stage0","stage1","stage2","stage3"};
        for(unsigned i=0;i<4;i++){set(g[i],cam::grant[i]);set(d[i],cam::grantDetail[i]);set(s[i],cam::socketStage[i]);}
        set("releaseStatus",permit::releaseStatus);set("registrationCount",cam::registrations);
        const char *att[]={"attempts0","attempts1","attempts2","attempts3","attempts4"};
        const char *first[]={"first0","first1","first2","first3","first4"};
        for(unsigned i=0;i<5;i++){set(att[i],cam::attempts[i]);set(first[i],cam::firstError[i]);}
        set("fileGrantDetail",cam::grantDetail[4]);
        set("vehicleEvents",vehicle::events());set("vehicleAge",vehicle::age());set("vehicleAttempts",__atomic_load_n(&vehicle::attempts,__ATOMIC_ACQUIRE));set("vehicleRegistered",__atomic_load_n(&vehicle::registered,__ATOMIC_ACQUIRE));set("vehicleLevel",__atomic_load_n(&vehicle::level,__ATOMIC_ACQUIRE));set("vehicleRestricted",__atomic_load_n(&vehicle::restricted,__ATOMIC_ACQUIRE));set("vehicleOther",__atomic_load_n(&vehicle::otherCount,__ATOMIC_ACQUIRE));set("vehicleGone",__atomic_load_n(&vehicle::goneCount,__ATOMIC_ACQUIRE));set("vehicleSlot",__atomic_load_n(&vehicle::lastSlot,__ATOMIC_ACQUIRE));set("vehicleWorker",__atomic_load_n(&vehicle::workerState,__ATOMIC_ACQUIRE));set("vehicleAllowed",vehicle::state());
        set("pictureAllowed",playPhase>=2&&!playTest&&pictureAllowed()?1:0);
        set("nativeBusy",nm::busy()?1:0);set("nativeStage",nm::netStage);set("nativeError",nm::netError);set("nativeBytes",nm::bytes);set("nativePackets",nm::packets);set("nativeDrops",nm::drops);set("nativeCodec",nm::codec);set("hevcKeys",nm::hevcKeys);set("hevcDepth",nm::hevcDepth);set("hevcProfile",nm::hevcProfile);set("clipFrames",nm::clipFrames);set("clipBytes",nm::clipBytes);set("clipIoError",nm::clipIoError);set("nativeUnits",nm::units);set("nativeHttp",nm::httpCode);set("nativeRtsp",nm::rtspCode);set("nativeSetup",nm::setupCode);set("nativePlay",nm::playCode);set("decoderStage",nd::stage);set("decoderError",nd::error);set("decoderFrames",nd::frames);set("decoderFed",nd::fed);set("decoderWidth",nd::width);set("decoderHeight",nd::height);set("hevcProbe",nd::hevc);
        if(playPhase==2&&!playTest&&pictureAllowed()&&shown&&last.state==FULL)publishFrame();set("playerManual",playManual?1:0);set("playerPhase",playPhase);set("playerResult",playResult);set("playerGrant",playGrant);
        set("fileCode",cam::codes[4]);set("fileError",cam::errors[4]);set("fileState",cam::fileState);set("fileStatus",cam::fileStatus);set("fileGrant",cam::grant[4]);set("fileBytes",cam::fileBytes);set("filePaths",cam::filePaths);if(fileRevision!=cam::fileRevision){fileRevision=cam::fileRevision;setString("filePreview",cam::filePreview);}
        if(lastRecordRevision!=cam::fileRevision||lastTotal!=cam::recordCount){
            lastRecordRevision=cam::fileRevision;lastTotal=cam::recordCount;shownRecords=lastTotal>24?24:lastTotal;lastRecords=0;set("recordReset",++recordReset);set("recordTotal",lastTotal);
        }
        for(unsigned i=lastRecords;i<shownRecords;i++){setString("recordItemName",cam::records[i].name);set("recordItemIndex",i);set("recordItemRevision",++recordItemRevision);}
        lastRecords=shownRecords;set("recordCount",shownRecords);publishThumb();
        set("codec",cam::videoCodec);set("setupCode",cam::setupCode);set("playCode",cam::playCode);set("rtpProof",cam::rtpProof);set("sessionError",cam::sessionError);set("streamStage",cam::streamStage);set("firstPlayCode",cam::firstPlayCode);set("playEarlyRtp",cam::playEarlyRtp);set("playAttempt",cam::playCount?cam::playAttempt+1:0);set("playCount",cam::playCount);if(streamRevision!=cam::streamRevision){streamRevision=cam::streamRevision;setString("playTarget",cam::playCount?cam::playUri[cam::playAttempt]:"");setString("playPrefix",cam::playPrefix);}
    }
    void publishFrame(){
        unsigned g=__atomic_load_n(&nd::frameGen,__ATOMIC_ACQUIRE);if(g==lastFrameGen)return;
        if(__atomic_exchange_n(&nd::frameLock,1,__ATOMIC_ACQUIRE))return;
        g=__atomic_load_n(&nd::frameGen,__ATOMIC_ACQUIRE);
        QString img=QString::fromWCharArray((const ushort_t*)nd::frameUrl,(int)nd::frameLen);
        nd::unlock(nd::frameLock);lastFrameGen=g;
        if(!pictureAllowed()||!shown||last.state!=FULL)return;
        QObject *r=reinterpret_cast<QObject*>(view->rootObject());if(r)r->setProperty("nativeFrame",QVariant(img));
    }
    void publishRoute(){
        using namespace routeinfo;
        set("routeRuns",runs);set("routeAddrStatus",addressStatus);set("routeBestStatus",bestStatus);set("routeTableStatus",tableStatus);set("routeTableCount",tableCount);set("routeFallback",routeFallback);set("routeIfaceStatus",interfaceStatus);
        set("routeDest",dest);set("routeMask",mask);set("routeHop",hop);set("routeType",type);set("routeMetric",metric);set("routeIndex",routeIndex);set("routeSelectedIndex",selectedIndex);set("routeSource",expectedSource);set("routeSubnet",sameSubnet);
        for(unsigned i=0;i<count;i++){char a[12]="ifaceIp00",b[12]="ifaceMask00",c[12]="ifaceId00";a[7]=c[7]=b[9]=(char)('0'+i/10);a[8]=c[8]=b[10]=(char)('0'+i%10);set(a,interfaces[i].ip);set(b,interfaces[i].mask);set(c,interfaces[i].index);}
        set("routeCount",count);
    }
    void setString(const char *name,const char *s){wchar_t w[260];int n=0;while(s[n]&&n<259){w[n]=(wchar_t)(unsigned char)s[n];++n;}w[n]=0;QObject *r=reinterpret_cast<QObject*>(view->rootObject());if(r)r->setProperty(name,QVariant(text(w)));}
    void set(const char *name,int v) { QObject *r=reinterpret_cast<QObject*>(view->rootObject()); if(r) r->setProperty(name,QVariant(v)); }
    void look() {
        Layout l=(reinterpret_cast<SystemUi*>(sysui)->*ivi_layout)();
        int now=l.state==COLLAPSED?1:2;
        if(described!=now) { described=now; describe(now==1); }
        bool visible=(l.state==TILE || l.state==FULL) && l.w>0 && l.h>0;
        if(memcmp(&l,&last,sizeof l)) {
            last=l;
            if(visible) {
                int y=l.y,h=l.h;
                if(l.state==TILE && l.free_y>l.y && l.free_y<l.y+l.h) { h-=l.free_y-l.y; y=l.free_y; }
                set("placeX",l.x); set("placeY",y); set("placeWidth",l.w>SCREEN_W?SCREEN_W:l.w);
                set("placeHeight",h>SCREEN_H?SCREEN_H:h); set("full",l.state==FULL);
            }
        }
        if(visible==shown) return;
        shown=visible; set("activePane",visible);
        if(visible) { view->as<QWindow>()->show(); view->as<QWindow>()->requestActivate(); }
        else view->as<QWindow>()->hide();
    }
    QQuickView *view; Layout last; bool shown; int described,settle; int ack=0,lastCommand=-1,blocked=0; int playPhase=0,playResult=0,playGrant=0,playerIndex=-1;unsigned playSince=0,lastRecords=0,shownRecords=0,lastTotal=0,recordReset=0,recordItemRevision=0,thumbRevision=0,thumbClear=0,lastRecordRevision=0,lastFrameGen=0,routeRevision=0,fileRevision=0,streamRevision=0;bool playerWfp=false,playTest=false,playManual=false,thumbWanted=false,thumbWfp=false; 
};
static void tile_metacall(QObject *o,QMetaObject::Call c,int id,void **a) {
    if(c!=QMetaObject::InvokeMetaMethod) return;
    TileShell *t=static_cast<TileShell*>(o);
    switch(id) { case 0:t->onWill();break;case 1:t->onDid();break;case 2:t->onFrame();break;case 3:t->onFull();break;case 4:t->onProbe(*(int*)a[1]);break;case 5:break; }
}
static bool link(void *from, const char *signal, TileShell *to, const char *slot)
{
  /* "2" and "1" are what Qt's SIGNAL and SLOT macros put in front */
  QMetaObject::Connection c = QObject::connect(reinterpret_cast<QObject *>(from), signal, to, slot, Qt::AutoConnection);
  if (!c.d) {
    wchar_t w[64];
    int i = 0;
    for (; signal[i] && i < 63; i++) w[i] = signal[i];
    w[i] = 0;
    ihu_log(L"[host] NOT connected: %s", w);
  }
  return c.d!=0;
}

static void on_qt_message(QtMsgType kind, const QMessageLogContext &, const QString &s) { ihu_log(L"[qt %d] %s", (int)kind, (const wchar_t *)s.utf16()); }

/* ---- start ---- */

/* QtArbiter passes the ID of this run and the package ID. Qt reads them to register the process with the unit, so they
 * must reach it; CE leaves the program's name out of the command line, and it is put back in front. */
static char *g_argv[18];
static int g_argc;
static void read_arguments()
{
  static char buf[1200];
  int o = 0;
  bool quoted = false;
  g_argv[g_argc++] = buf;
  const char *name = "SensusDashcam.exe";
  while ((buf[o++] = *name++)) {}
  for (const wchar_t *c = ihu_cmdline; c && *c && g_argc < 17 && o < 1190;) {
    if (*c == ' ' || *c == '\t') { c++; continue; }
    g_argv[g_argc++] = buf + o;
    for (; *c && o < 1190 && (quoted || (*c != ' ' && *c != '\t')); c++) {
      if (*c == '"') quoted = !quoted;
      else buf[o++] = *c < 128 ? (char)*c : '?';
    }
    buf[o++] = 0;
  }
}
extern "C" int ihu_main(void) {
    wchar_t path[320];
    int n=(int)GetModuleFileNameW(0,g_dir,260);
    if(n<=0 || n>=260) return 1;
    while(n>0 && g_dir[n-1]!=L'\\') --n;
    if(n<2) return 1;
    g_dir[n]=0;
    nm::cleanupStale();
    // Do not write to the car's settings or hold a service open.
    read_arguments();
    qInstallMessageHandler(on_qt_message);
    new(ihu_alloc(1024)) QGuiApplication(g_argc,g_argv,0x050100);
    QQuickView *view=new(ihu_alloc(1024)) QQuickView(0);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->as<QWindow>()->resize(SCREEN_W,SCREEN_H);
    view->as<QQuickWindow>()->setColor(QColor(Qt::transparent));
    if(!load_ivi()) return 2;
    tile_meta.superdata=object_meta;
    TileShell *shell=new(ihu_alloc(sizeof(TileShell)+64)) TileShell(view);
    link(view,"2frameSwapped()",shell,"1onFrame()");
    link(sysui,"2notifyWillSetWidgetState()",shell,"1onWill()");
    link(sysui,"2notifyDidSetWidgetState()",shell,"1onDid()");
    wsprintfW(path,L"%sqml\\main.qml",g_dir);
    view->setSource(QUrl::fromLocalFile(text(path)));
    if(!view->rootObject()) { wsprintfW(path,L"%sqml\\problem.qml",g_dir); view->setSource(QUrl::fromLocalFile(text(path))); }
    if(!view->rootObject()) return 1;
    link(view->rootObject(),"2wantsFullScreen()",shell,"1onFull()");
    bool connected=link(view->rootObject(),"2probe(int)",shell,"1onProbe(int)");
    reinterpret_cast<QObject*>(view->rootObject())->setProperty("probeConnected",QVariant((int)connected));
    shell->begin();
    int result=QGuiApplication::exec();
    vehicle::stop();nd::stop();thumb::cancel();
    if(!nm::busy())nm::cleanupClip();
    if(cam::active())cam::stop(6);
    fw::close();return result;
}



