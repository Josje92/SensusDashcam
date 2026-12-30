#include <cassert>
#include "../src/protocol.h"
int main(){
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
}
