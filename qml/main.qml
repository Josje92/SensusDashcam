import QtQuick 2.0
Item {
 id: root
 width: 768; height: 1024
 property int placeX: 0; property int placeY: 0
 property int placeWidth: 0; property int placeHeight: 0
 property int full: 0; property int activePane: 0
 property int gatewayCount: 0; property int adapterError: -1
 property int gateway0: 0; property int gateway1: 0; property int gateway2: 0; property int gateway3: 0
 property int gateway4: 0; property int gateway5: 0; property int gateway6: 0; property int gateway7: 0
 property int phase: 0; property int httpCode: 0; property int rtspCode: 0
 property int httpError: 0; property int rtspError: 0
 property int versionCode: 0; property int versionError: 0
 property int describeCode: 0; property int describeError: 0
 property int xmlMatch: 0; property int sdpMatch: 0
 property int localIp: 0; property int targetIp: 0; property int tcpMask: 0; property int step: 0
 property int surveys: 0; property int nativeAck: 0; property int lastCommand: -1
 property int blocked: 0; property int probeConnected: -1; property int taps: 0
 property int sent: -1
 property int registered: 0
 property int grant0: 0; property int grant1: 0; property int grant2: 0; property int grant3: 0
 property int detail0: 0; property int detail1: 0; property int detail2: 0; property int detail3: 0
 property int stage0: 0; property int stage1: 0; property int stage2: 0; property int stage3: 0
 property int releaseStatus: 0
 property int codec: 0; property int setupCode: 0; property int playCode: 0
 property int rtpProof: 0; property int sessionError: 0; property int streamStage: 0
 function permission(g,d) {
   if(!registered) return "Raw socket"
   if(g===1) return "Granted"
   if(g===2) return "Accepted; no callback"
   if(g===3) return "Waiting"
   if(g===-2) return "StreamCore unavailable"
   if(g===-3) return "No instance"
   if(g===-4) return "Callback registration failed"
   if(g===-5) return "Connection request rejected ("+d+")"
   if(g===-6) return "Control request rejected ("+d+")"
   if(g===-7) return "Callback refused ("+d+")"
   return "Not tried"
 }
 function stageLabel(n) { return ["—","socket","ioctl/bind","connect","select/SO_ERROR","send","recv"][n]||"?" }
 function command(n) { taps++; sent=n; probe(n) }
 property bool busy: (phase >= 1 && phase <= 3) || phase===7
 signal wantsFullScreen()
 signal probe(int what)
 function ip(n) { return ((n>>>24)&255)+"."+((n>>>16)&255)+"."+((n>>>8)&255)+"."+(n&255) }
 function result(code,error,bit) { return code>0?"Response "+code: code<0?"Unexpected reply":error?"Socket error "+error+((tcpMask&bit)?" (TCP connected)":""):(tcpMask&bit)?"TCP connected, no reply":"No response yet" }
 Rectangle {
   x: root.placeX; y: root.placeY; width: root.placeWidth; height: root.placeHeight
   color: "#101820"; clip: true
   Text { anchors.centerIn: parent; visible: !root.full; text: "Dashcam\nTap to open"; color: "white"; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 26 }
   MouseArea { anchors.fill: parent; enabled: !root.full; onClicked: root.wantsFullScreen() }
   Flickable {
     anchors.fill: parent; visible: root.full===1; clip: true; contentWidth: width; contentHeight: panel.height+40
     Column {
       id: panel; x: 24; y: 20; width: parent.width-48; spacing: 14
       Text { text: "Dashcam · 0.1.3"; font.pixelSize: 34; font.bold: true; color: "white" }
       Text { width: parent.width; text: "Parked only • Connect the car to the dashcam Wi-Fi in Sensus settings, then return here. Close the phone app first."; font.pixelSize: 23; wrapMode: Text.WordWrap; color: "#d1d9e0" }
       Rectangle {
         width: parent.width; height: 74; radius: 8; color: directTap.pressed?"#34795d":"#245143"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Test Mangoal live stream"; font.pixelSize: 25; color: "white" }
         MouseArea { id: directTap; anchors.fill: parent; enabled: !root.busy; onClicked: root.command(2) }
       }
       Rectangle {
         width: parent.width; height: 55; radius: 8; color: "#283947"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Compare direct socket (previous test)"; font.pixelSize: 22; color: "white" }
         MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.command(3) }
       }
       Text { width: parent.width; text: "Touch: "+root.taps+" · Native: "+root.nativeAck+" · Signal: "+(root.probeConnected===1?"OK":root.probeConnected===0?"FAILED":"unknown")+(root.blocked?" · command blocked":""); color: root.taps>root.nativeAck?"#e8bc78":"#a8c9dc"; font.pixelSize: 19; wrapMode: Text.WordWrap }
       Rectangle {
         width: parent.width; height: 68; radius: 8; color: "#254965"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Find local camera gateway"; font.pixelSize: 24; color: "white" }
         MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.command(1) }
       }
       Text { width: parent.width; text: root.surveys===0?"No gateway survey yet":"Survey "+root.surveys+": "+(root.adapterError!==0?"Adapter API error "+root.adapterError:root.gatewayCount===0?"No private gateway found. Direct test still available.":root.gatewayCount+" gateway(s) found."); font.pixelSize: 22; color: "#b1c8d8"; wrapMode: Text.WordWrap }
       Repeater {
         model: root.gatewayCount
         Rectangle {
           width: panel.width; height: 62; radius: 8; color: "#254965"; opacity: root.busy?0.5:1
           Text { anchors.centerIn: parent; text: "Test "+root.ip([root.gateway0,root.gateway1,root.gateway2,root.gateway3,root.gateway4,root.gateway5,root.gateway6,root.gateway7][index]); color: "white"; font.pixelSize: 25 }
           MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.command(10+index) }
         }
       }
       Rectangle { width: parent.width; height: 2; color: "#33444e" }
       Text { text: "Connection results"; color: "white"; font.pixelSize: 28; font.bold: true }
       Text { width: parent.width; text: root.busy?(root.phase===7?"Registering: ":"Testing: ")+(["HTTP","RTSP","Version API","Stream description"][root.step]||"Finishing")+"…":root.phase===4?"Test finished":root.phase===5?"Gateway changed or socket API unavailable":root.phase===6?"Stopped":"Ready"; color: "#b1c8d8"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "HTTP (80): "+root.result(root.httpCode,root.httpError,1)+"\n"+root.permission(root.grant0,root.detail0)+" · "+root.stageLabel(root.stage0); color: "white"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "RTSP (554): "+root.result(root.rtspCode,root.rtspError,2)+"\n"+root.permission(root.grant1,root.detail1)+" · "+root.stageLabel(root.stage1); color: "white"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "Target: "+(root.targetIp?root.ip(root.targetIp):"—")+" · Local: "+(root.localIp?root.ip(root.localIp):"unknown"); color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "Novatek version API: "+root.result(root.versionCode,root.versionError,4)+(root.xmlMatch?" · XML match":"")+"\n"+root.permission(root.grant2,root.detail2)+" · "+root.stageLabel(root.stage2); color: "white"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "RTSP /novatek/sub: "+root.result(root.describeCode,root.describeError,8)+(root.sdpMatch?" · video SDP":"")+"\n"+root.permission(root.grant3,root.detail3)+" · "+root.stageLabel(root.stage3); color: "white"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "Codec: "+(["Unknown","H.264","H.265","JPEG","Other"][root.codec]||"Unknown")+" · SETUP: "+(root.setupCode||"—")+" · PLAY: "+(root.playCode||"—"); color: "white"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: root.rtpProof?"RTP video packet received":root.sessionError?(["","Incomplete or oversized RTSP response","Unsupported or missing video track","TCP SETUP rejected or unsupported","PLAY rejected","Unexpected RTP framing","Session timed out","Connection closed or socket failure"][root.sessionError]||"Stream failed")+" (stage "+root.streamStage+")":root.busy&&root.streamStage?"Waiting for video transport…":"RTP video packet not confirmed"; font.pixelSize: 22; color: root.rtpProof?"#72d7a4":"#b1c8d8"; wrapMode: Text.WordWrap }
       Rectangle {
          width: parent.width; height: 58; radius: 8; color: "#794332"; visible: root.busy
          Text { anchors.centerIn: parent; text: "Stop test"; font.pixelSize: 23; color: "white" }
          MouseArea { anchors.fill: parent; onClicked: root.command(0) }
       }
       Text { width: parent.width; text: "Diagnostic build: no video, camera settings or recording controls. RTP test does not decode or display video."; font.pixelSize: 20; color: "#a6b5c1"; wrapMode: Text.WordWrap }
     }
   }
 }
}
