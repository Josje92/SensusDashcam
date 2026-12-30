#!/usr/bin/env python3
"""Read-only, bounded HTTP/RTSP test from a Mac connected to your own dashcam."""
import argparse, ipaddress, socket
def probe(ip, port, request):
    try:
        with socket.create_connection((str(ip),port), timeout=4) as s:
            s.settimeout(4)
            s.sendall(request.encode("ascii"))
            data = b""
            while b"\n" not in data and len(data)<256:
                chunk=s.recv(256-len(data))
                if not chunk: break
                data += chunk
            print(f"{port}: {data.splitlines()[0].decode('ascii','replace') if data else 'no response'}")
    except OSError as exc:
        print(f"{port}: {exc}")
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ip",type=ipaddress.IPv4Address,help="dashcam router IP from Wi-Fi settings")
    ip=parser.parse_args().ip
    if not any(ip in ipaddress.ip_network(n) for n in ("10.0.0.0/8","172.16.0.0/12","192.168.0.0/16")):
        parser.error("Use a private IPv4 address")
    probe(ip,80,f"GET / HTTP/1.0\r\nHost: {ip}\r\nConnection: close\r\n\r\n")
    probe(ip,554,f"OPTIONS rtsp://{ip}:554/ RTSP/1.0\r\nCSeq: 1\r\n\r\n")
if __name__=="__main__": main()
