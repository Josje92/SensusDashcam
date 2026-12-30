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
 property bool busy: phase >= 1 && phase <= 3
 signal wantsFullScreen()
 signal probe(int what)
 function ip(n) { return ((n>>>24)&255)+"."+((n>>>16)&255)+"."+((n>>>8)&255)+"."+(n&255) }
 function result(code,error) { return code>0?"Response "+code: code<0?"Unexpected reply":error?"Socket error "+error:"No response yet" }
 Rectangle {
   x: root.placeX; y: root.placeY; width: root.placeWidth; height: root.placeHeight
   color: "#101820"; clip: true
   Text { anchors.centerIn: parent; visible: !root.full; text: "Dashcam\nTap to open"; color: "white"; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 26 }
   MouseArea { anchors.fill: parent; enabled: !root.full; onClicked: root.wantsFullScreen() }
   Flickable {
     anchors.fill: parent; visible: root.full===1; clip: true; contentWidth: width; contentHeight: panel.height+40
     Column {
       id: panel; x: 24; y: 20; width: parent.width-48; spacing: 14
       Text { text: "Dashcam"; font.pixelSize: 38; font.bold: true; color: "white" }
       Text { width: parent.width; text: "Parked only • Connect the car to the dashcam Wi-Fi in Sensus settings, then return here. Close the phone app first."; font.pixelSize: 23; wrapMode: Text.WordWrap; color: "#d1d9e0" }
       Rectangle {
         width: parent.width; height: 68; radius: 8; color: "#254965"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Find local camera gateway"; font.pixelSize: 24; color: "white" }
         MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.probe(1) }
       }
       Text { width: parent.width; text: root.adapterError===-1?"No network survey yet":root.adapterError!==0?"Adapter API error "+root.adapterError:root.gatewayCount===0?"No private gateway found. Check Wi-Fi.":"Select only the router IP shown for your dashcam."; font.pixelSize: 22; color: "#b1c8d8"; wrapMode: Text.WordWrap }
       Repeater {
         model: root.gatewayCount
         Rectangle {
           width: panel.width; height: 62; radius: 8; color: "#254965"; opacity: root.busy?0.5:1
           Text { anchors.centerIn: parent; text: "Test "+root.ip([root.gateway0,root.gateway1,root.gateway2,root.gateway3,root.gateway4,root.gateway5,root.gateway6,root.gateway7][index]); color: "white"; font.pixelSize: 25 }
           MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.probe(10+index) }
         }
       }
       Rectangle { width: parent.width; height: 2; color: "#33444e" }
       Text { text: "Connection results"; color: "white"; font.pixelSize: 28; font.bold: true }
       Text { width: parent.width; text: root.busy?"Testing (up to 8 seconds)…":root.phase===4?"Test finished":root.phase===5?"Gateway changed or socket API unavailable":root.phase===6?"Stopped":"Ready"; color: "#b1c8d8"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "HTTP (80): "+root.result(root.httpCode,root.httpError); color: "white"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "RTSP (554): "+root.result(root.rtspCode,root.rtspError); color: "white"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Rectangle {
          width: parent.width; height: 58; radius: 8; color: "#794332"; visible: root.busy
          Text { anchors.centerIn: parent; text: "Stop test"; font.pixelSize: 23; color: "white" }
          MouseArea { anchors.fill: parent; onClicked: root.probe(0) }
       }
       Text { width: parent.width; text: "Diagnostic build: no video, camera settings or recording controls. A protocol response is not proof of playback."; font.pixelSize: 20; color: "#a6b5c1"; wrapMode: Text.WordWrap }
     }
   }
 }
}
