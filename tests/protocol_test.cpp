#include <cassert>
#include "../src/protocol.h"
#include "../src/rtsp_session.h"
#include "../src/recordings.h"
#include "../src/retry.h"
#include "../src/route_info.h"
#include "../src/firewall_scope.h"
#include "../src/media_protocol.h"
static unsigned pictures=0,lastSize=0;static unsigned char lastNal=0;
static void capture(const mp::B*p,mp::U n,void*){++pictures;lastSize=n;if(n>=5)lastNal=p[4];}
static void mediaTests(){
 static mp::Rtp r; r.reset();unsigned char a[]={0x80,0xe0,0,1,0,0,0,1,0,0,0,1,0x65,0xaa};
 r.packet(a,sizeof a,96,capture,0);assert(pictures==1&&lastSize==6&&lastNal==0x65&&r.packets==1);
 unsigned char b[]={0x80,0x60,0,2,0,0,0,2,0,0,0,1,0x7c,0x85,0xab};
 unsigned char c[]={0x80,0xe0,0,3,0,0,0,2,0,0,0,1,0x7c,0x45,0xcd};
 r.packet(b,sizeof b,96,capture,0);r.packet(c,sizeof c,96,capture,0);assert(pictures==2&&lastSize==7&&lastNal==0x65);
 c[3]=5;r.packet(c,sizeof c,96,capture,0);assert(pictures==2&&r.drops>0);
 const unsigned char annex[]={0,0,0,1,0x67,0x42,0,0x1e,0,0,1,0x68,0x99};
 assert(mp::hasNal(annex,sizeof annex,7)&&mp::hasNal(annex,sizeof annex,8)&&!mp::hasNal(annex,sizeof annex,5));
 static mp::Ts ts;ts.reset();unsigned char empty[188]={0x47,0x1f,0xff,0x10};ts.input(empty,188,capture,0);assert(ts.packets==1&&ts.pid==-1);
}
int main(){mediaTests();
 {cam::Recording r[3]={};assert(cam::safePath({"A:\\CARDV\\20261230121212_1.TS",cam::strLength("A:\\CARDV\\20261230121212_1.TS")},r[0]));
  const char *x="A:\\CARDV\\20261231121212_2.TS",*y="A:\\CARDV\\20261229121212_3.TS";
  assert(cam::safePath({x,cam::strLength(x)},r[1]));assert(cam::safePath({y,cam::strLength(y)},r[2]));cam::sortRecordings(r,3);assert(cam::starts({r[0].name,cam::strLength(r[0].name)},"20261231"));}

    assert(fwscope::allowed(0xc0a801feu,80,6));
    assert(fwscope::allowed(0xc0a801feu,554,6));
    assert(!fwscope::allowed(0xc0a801feu,443,6));
    assert(!fwscope::allowed(0xc0a801feu,80,17));
    assert(!fwscope::allowed(0xc0a80101u,80,6));
    for(unsigned port=0;port<=65535;port++)assert(fwscope::allowed(0xc0a801feu,port,6)==(port==80||port==554));
    assert(!fwscope::allowed(0,80,6));
    assert(!fwscope::allowed(0xffffffffu,554,6));
    assert(!fwscope::allowed(0xc0a801feu,554,17));
    cam::U ip=0;
    assert(cam::parseIp("192.168.169.1",ip)&&ip==0xc0a8a901u&&cam::privateIp(ip));
    assert(cam::parseIp("172.31.0.1",ip)&&cam::privateIp(ip));
    assert(cam::parseIp("172.32.0.1",ip)&&!cam::privateIp(ip));
    assert(!cam::parseIp("192.168.256.1",ip)); assert(!cam::parseIp("192.168.1.1x",ip));
    assert(!cam::parseIp("1.2.3",ip));
    assert(cam::status("HTTP/1.1 200 OK",15,false)==200);
    assert(cam::status("RTSP/1.0 401 Unauthorized",25,true)==401);
    assert(cam::status("HTTP/1.0 404 Not Found",22,false)==404);
    assert(cam::status("RTSP/1.0 200",11,true)==0);
    assert(cam::status("HTTP/1.1 200 OK",15,true)==-1);
    assert(cam::status("HTTP/1.1 xyz",12,false)==-1);
    assert(cam::contains("abc<Cmd>3012</Cmd>",18,"<Cmd>3012</Cmd>"));
    assert(!cam::contains("abc",3,"abc!"));
    assert(cam::contains("v=0\r\nm=video",12,"m=video"));
    const char *sdp="v=0\r\nm=video 0 RTP/AVP 96\r\na=rtpmap:96 H264/90000\r\na=control:trackID=0\r\nm=audio 0 RTP/AVP 97\r\na=control:trackID=1\r\n";
    char track[200],session[80];int codec,pt;
    assert(cam::videoTrack({sdp,cam::strLength(sdp)},track,sizeof track,codec,pt)&&codec==1&&pt==96&&cam::starts({track,cam::strLength(track)},"trackID=0"));
    char setup[200],targets[3][200];
    const char *base="rtsp://192.168.1.254:554/novatek/sub/";
    assert(cam::resolveControl(base,{"trackID=0",9},setup,sizeof setup));
    assert(cam::sameText(setup,"rtsp://192.168.1.254:554/novatek/sub/trackID=0"));
    assert(cam::playTargets({sdp,cam::strLength(sdp)},base,setup,targets)==2&&cam::sameText(targets[0],setup)&&cam::sameText(targets[1],base));
    const char *aggregate="v=0\r\na=control:*\r\nm=video 0 RTP/AVP 96\r\na=control:trackID=0\r\n";
    assert(cam::playTargets({aggregate,cam::strLength(aggregate)},base,setup,targets)==2&&cam::sameText(targets[0],base));
    const char *bad="m=video 0 RTP/AVP 96\r\na=control:rtsp://other/track\r\n";
    assert(!cam::videoTrack({bad,cam::strLength(bad)},track,sizeof track,codec,pt));
    const char *msg="RTSP/1.0 200 OK\r\nContent-Length: 4\r\nSession: test1;timeout=60\r\n\r\nbody";
    assert(cam::messageLength(msg,cam::strLength(msg)-1,4096)==0);
    assert(cam::messageLength(msg,cam::strLength(msg),4096)==(int)cam::strLength(msg));
    assert(cam::sessionId({msg,cam::strLength(msg)},session,sizeof session)&&cam::starts({session,cam::strLength(session)},"test1"));
    const char packet[17]={0x24,0,0,13,(char)0x80,96,0,0,0,0,0,0,0,0,0,0,1};
    assert(cam::interleavedPacket(packet,16,96)==0);
    assert(cam::interleavedPacket(packet,17,96)==1);
    assert(cam::interleavedPacket(packet,17,97)==17);
    const char *files="<LIST><FPATH>A:\\DCIM\\VIDEO_001.MP4</FPATH><FPATH>A:\\DCIM\\VIDEO_001.MP4</FPATH><FPATH>A:\\DCIM\\..\\x.mp4</FPATH><FPATH>A:\\DCIM\\file.JPG</FPATH><FPATH>A:\\DCIM\\SAFE.MOV</FPATH><FPATH>https://bad/file.mp4</FPATH></LIST>";
    cam::Recording rec[3];
    assert(cam::parseRecordings({files,cam::strLength(files)},rec,3)==2);
    assert(cam::starts({rec[0].path,cam::strLength(rec[0].path)},"/DCIM/VIDEO_001.MP4"));
    assert(cam::starts({rec[1].name,cam::strLength(rec[1].name)},"SAFE.MOV"));
    const char *ts="A:\\CARDV\\EMR\\20260725183041_000011.TS";
    assert(cam::safePath({ts,cam::strLength(ts)},rec[0]));
    assert(cam::sameText(rec[0].path,"/CARDV/EMR/20260725183041_000011.TS"));
    const char *escape="A:\\CARDV\\..\\x.ts";
    assert(!cam::safePath({escape,cam::strLength(escape)},rec[0]));
    assert(cam::number({"524288",6})==524288);
    assert(cam::number({"2147483648",10})==-1);
    assert(cam::retrySocket(true,1,1,0,0,false,10013));
    assert(cam::retrySocket(true,2,2,0,0,false,10060));
    assert(!cam::retrySocket(true,-7,1,0,0,false,10013));
    assert(!cam::retrySocket(true,1,3,0,0,false,10060));
    assert(!cam::retrySocket(true,1,1,200,0,false,10060));
    assert(!cam::retrySocket(true,1,1,0,8,false,10060));
    assert(!cam::retrySocket(true,1,1,0,0,true,10060));
    assert(routeinfo::fromNetwork(0x012212c6u)==0xc6122201u);
    assert(routeinfo::onSubnet(0xc0a80122u,0xffffff00u,0xc0a801feu));
    assert(!routeinfo::onSubnet(0xc6122201u,0xffff0000u,0xc0a801feu));
    routeinfo::Interface ifs[2];bool valid=false;
    unsigned table[]={1,0x012212c6u,42,0x0000ffffu,0,0,0};
    assert(routeinfo::readAddresses(table,sizeof table,ifs,2,valid)==1&&valid&&ifs[0].index==42&&ifs[0].ip==0xc6122201u);
    assert(routeinfo::readAddresses(table,8,ifs,2,valid)==0&&!valid);
    assert(routeinfo::prefixLength(0xffffff00u)==24&&routeinfo::prefixLength(0xff00ff00u)==-1);
    unsigned routes[29]={};routes[0]=2;routes[1+5]=4;routes[1+9]=10;routes[15]=0x0001a8c0u;routes[15+1]=0x00ffffffu;routes[15+4]=22;routes[15+5]=3;routes[15+9]=20;
    routeinfo::BestRow best={};unsigned rc=0;
    assert(routeinfo::routeCandidate(routes,sizeof routes,0xc0a801feu,best,rc)&&rc==2&&best.index==22);
}
