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
 property int scopedTest: 0; property int fwRuns: 0; property int fwStage: 0; property int fwCode: 0; property int fwVerified: 0; property int fwActive: 0; property int fwCloseCode: 0; property int fwApiMask: 0; property int fwApiChecked: 0; property int fwReadbackMethod: 0; property int fwKeyCode: 0; property int fwIdCode: 0; property int fwAdded: 0; property int fwIdLow: 0; property int fwIdHigh: 0
 property int grant0: 0; property int grant1: 0; property int grant2: 0; property int grant3: 0
 property int detail0: 0; property int detail1: 0; property int detail2: 0; property int detail3: 0
 property int stage0: 0; property int stage1: 0; property int stage2: 0; property int stage3: 0
 property int releaseStatus: 0
 property int routeRuns: 0; property int routeCount: 0; property int routeAddrStatus: -1; property int routeBestStatus: -1; property int routeTableStatus: -1; property int routeTableCount: 0; property int routeFallback: 0; property int routeIfaceStatus: -1
 property int routeDest: 0; property int routeMask: 0; property int routeHop: 0; property int routeType: 0; property int routeMetric: 0; property int routeIndex: 0; property int routeSelectedIndex: 0; property int routeSource: 0; property int routeSubnet: 0
 property int ifaceIp00: 0; property int ifaceMask00: 0; property int ifaceId00: 0
 property int ifaceIp01: 0; property int ifaceMask01: 0; property int ifaceId01: 0
 property int ifaceIp02: 0; property int ifaceMask02: 0; property int ifaceId02: 0
 property int ifaceIp03: 0; property int ifaceMask03: 0; property int ifaceId03: 0
 property int ifaceIp04: 0; property int ifaceMask04: 0; property int ifaceId04: 0
 property int ifaceIp05: 0; property int ifaceMask05: 0; property int ifaceId05: 0
 property int ifaceIp06: 0; property int ifaceMask06: 0; property int ifaceId06: 0
 property int ifaceIp07: 0; property int ifaceMask07: 0; property int ifaceId07: 0
 property int ifaceIp08: 0; property int ifaceMask08: 0; property int ifaceId08: 0
 property int ifaceIp09: 0; property int ifaceMask09: 0; property int ifaceId09: 0
 property int ifaceIp10: 0; property int ifaceMask10: 0; property int ifaceId10: 0
 property int ifaceIp11: 0; property int ifaceMask11: 0; property int ifaceId11: 0
 function iface(prefix,i) { return root[prefix+(i<10?"0":"")+i] }
 function apiStatus(n) { return n===-1?"Unavailable":n===0?"OK":"Error "+n }
 property int registrationCount: 0
 property int attempts0: 0; property int attempts1: 0; property int attempts2: 0; property int attempts3: 0; property int attempts4: 0
 property int first0: 0; property int first1: 0; property int first2: 0; property int first3: 0; property int first4: 0
 property int fileGrantDetail: 0
 function attemptsLabel(n,e) { return " · "+n+" attempt(s)"+(e?" · first error "+e:"") }
 property int vehicleRegistered: 0; property int vehicleLevel: -1; property int vehicleRestricted: -1; property int vehicleAllowed: -1
 property int playerPhase: 0; property int playerResult: 0; property int playerGrant: 0
 property string mediaUrl: ""; property string lastPlayerStatus: ""; property string playerBackend: "Not tested"
 property int fileCode: 0; property int fileError: 0; property int fileState: 0; property int fileStatus: -999; property int fileGrant: 0; property int recordCount: 0
 property int fileBytes: 0; property int filePaths: 0; property string filePreview: ""
 property string record00: ""
 property string record01: ""
 property string record02: ""
 property string record03: ""
 property string record04: ""
 property string record05: ""
 property string record06: ""
 property string record07: ""
 property string record08: ""
 property string record09: ""
 property string record10: ""
 property string record11: ""
 property string record12: ""
 property string record13: ""
 property string record14: ""
 property string record15: ""
 property string record16: ""
 property string record17: ""
 property string record18: ""
 property string record19: ""
 property string record20: ""
 property string record21: ""
 property string record22: ""
 property string record23: ""
 function recordName(i) { return root["record"+(i<10?"0":"")+i] }
 function playerMessage() { return ["", "Stopped", "", "Vehicle not confirmed stationary / app hidden", "Test ended or vehicle signal missing", "Qt Multimedia module unavailable", "Network registration refused"][playerResult]||"" }
 onPlayerPhaseChanged: if(playerPhase===1) { lastPlayerStatus=""; playerBackend="Loading Qt Multimedia" }
 property int codec: 0; property int setupCode: 0; property int playCode: 0
 property int rtpProof: 0; property int sessionError: 0; property int streamStage: 0
 property int firstPlayCode: 0; property int playAttempt: 0; property int playCount: 0; property string playTarget: ""; property string playPrefix: ""; property int playEarlyRtp: 0
 function permission(g,d) {
   if(scopedTest) return "Destination WFP ("+fwVerified+"/2 verified)"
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
 property bool busy: (phase >= 1 && phase <= 3) || phase===7 || phase===8 || phase===9 || playerPhase!==0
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
       Text { text: "Dashcam · 0.1.12"; font.pixelSize: 34; font.bold: true; color: "white" }
       Text { width: parent.width; text: "Parked only • Connect Sensus to dashcam Wi-Fi and close phone app. The combined diagnostics can take up to 2 minutes."; font.pixelSize: 23; wrapMode: Text.WordWrap; color: "#d1d9e0" }
       Rectangle {
         width: parent.width; height: 74; radius: 8; color: "#245143"; opacity: root.busy||root.fwActive?0.5:1
         Text { anchors.centerIn: parent; text: "Destination firewall test · Mangoal"; font.pixelSize: 25; color: "white" }
         MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive; onClicked: root.command(8) }
       }
       Text { width: parent.width; text: "Temporary permission for all IHU apps to 192.168.1.254 TCP 80/554 only. Ends after test, stop, or leaving view (60 s probe limit)."; color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Text { width: parent.width; visible: root.fwRuns>0; text: "Firewall: "+(["","Load WFP","Resolve WFP APIs","Destination scope","Open dynamic session","Add sublayer","Add HTTP rule","Verify HTTP rule","Add RTSP rule","Verify RTSP rule","Both rules verified"][root.fwStage]||"Unknown")+" · "+root.fwVerified+"/2 verified"+(root.fwCode?" · error 0x"+(root.fwCode>>>0).toString(16):"")+"\n"+(root.fwActive?(root.fwCloseCode?"Cleanup failed; retrying (0x"+(root.fwCloseCode>>>0).toString(16)+")":"Temporary session open"):"No active rule session"); color: root.fwCode||root.fwCloseCode?"#e8bc78":"#72d7a4"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; visible: root.fwAdded>0; text: "Added: "+root.fwAdded+"/2 · Last ID: "+(root.fwIdHigh>>>0).toString(16)+":"+(root.fwIdLow>>>0).toString(16)+" · Readback: "+(root.fwReadbackMethod===1?"GUID":root.fwReadbackMethod===2?"numeric ID":"none")+(root.fwKeyCode?" · GUID error 0x"+(root.fwKeyCode>>>0).toString(16):"")+(root.fwIdCode?" · ID error 0x"+(root.fwIdCode>>>0).toString(16):""); color: "#b1c8d8"; font.pixelSize: 21; wrapMode: Text.WordWrap }
       Column {
         width: parent.width; spacing: 3; visible: root.fwApiChecked===1
         Text { width: parent.width; text: (root.fwApiMask & 15)===15?"Homebrew base APIs: 4/4 available":"Homebrew base APIs: one or more missing"; color: (root.fwApiMask & 15)===15?"#72d7a4":"#e8bc78"; font.pixelSize: 22; wrapMode: Text.WordWrap }
         Repeater {
           model: ["FwpmEngineOpen0","FwpmEngineClose0","FwpmSubLayerAdd0","FwpmFilterAdd0","FwpmFilterGetById0","FwpmGetAppIdFromFileName0","FwpmFreeMemory0","FwpmFilterGetByKey0"]
           Text { width: panel.width; text: ((root.fwApiMask & (1<<index))?"OK   ":(index===5||index===4||index===7)?"OPTIONAL / absent   ":"MISSING   ")+modelData; color: ((root.fwApiMask & (1<<index))||index===5||index===4||index===7)?"#b1c8d8":"#e8bc78"; font.pixelSize: 18; wrapMode: Text.WordWrap }
         }
       }
       Rectangle {
         width: parent.width; height: 65; radius: 8; color: "#365472"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Network topology · read only"; font.pixelSize: 25; color: "white" }
         MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.command(7) }
       }
       Column {
         width: parent.width; spacing: 8; visible: root.routeRuns>0
         Text { width: parent.width; text: "IHU network snapshot #"+root.routeRuns; font.pixelSize: 26; font.bold: true; color: "white" }
         Text { width: parent.width; text: "Target: 192.168.1.254 · BestRoute "+root.apiStatus(root.routeBestStatus)+" · BestInterface "+root.apiStatus(root.routeIfaceStatus); font.pixelSize: 21; color: "#b1c8d8"; wrapMode: Text.WordWrap }
         Text { width: parent.width; visible: root.routeBestStatus===0||root.routeFallback===1; text: (root.routeFallback?"Route candidate: ":"Destination: ")+root.ip(root.routeDest)+" / "+root.ip(root.routeMask)+"\nNext hop: "+root.ip(root.routeHop)+" · Interface #"+root.routeIndex+" · Type "+root.routeType+"\nSource candidate: "+(root.routeSource?root.ip(root.routeSource):"unknown")+" · Metric "+root.routeMetric; font.pixelSize: 22; color: "white"; wrapMode: Text.WordWrap }
         Text { width: parent.width; text: "Route table: "+root.apiStatus(root.routeTableStatus)+" · "+root.routeTableCount+" rows\nAddress table: "+root.apiStatus(root.routeAddrStatus)+" · "+root.routeCount+" shown"+(root.routeAddrStatus===0?(root.routeSubnet?" · Target subnet visible":" · No direct target subnet"):""); font.pixelSize: 22; color: "#b1c8d8"; wrapMode: Text.WordWrap }
         Text { width: parent.width; visible: root.routeIfaceStatus===0; text: "BestInterface index: "+root.routeSelectedIndex; font.pixelSize: 21; color: "white" }
         Repeater {
           model: root.routeCount
           Text { width: panel.width; text: "#"+root.iface("ifaceId",index)+" · "+root.ip(root.iface("ifaceIp",index))+" / "+root.ip(root.iface("ifaceMask",index)); font.pixelSize: 22; color: "white"; wrapMode: Text.WordWrap }
         }
       }
       Rectangle {
         width: parent.width; height: 65; radius: 8; color: "#245143"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Live View · experimental"; font.pixelSize: 25; color: "white" }
         MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.command(4) }
       }
       Rectangle {
         width: parent.width; height: 65; radius: 8; color: "#254965"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Recordings · temporary camera access"; font.pixelSize: 25; color: "white" }
         MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.command(5) }
       }
       Text { width: parent.width; text: "Vehicle: "+(root.vehicleRegistered<0?"signal unavailable":root.vehicleAllowed===1?"level 0 / unrestricted (recent)":root.vehicleAllowed===0?"restricted or moving":"waiting for fresh signal")+" · Level "+root.vehicleLevel+" · Restriction "+root.vehicleRestricted; color: root.vehicleAllowed===1?"#72d7a4":"#e8bc78"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Rectangle {
         width: parent.width; height: root.playerPhase!==0? Math.round(width*9/16):0; visible: root.playerPhase!==0; color: "#000000"; clip: true
         Loader {
           id: playerLoader; anchors.fill: parent; active: root.playerPhase!==0 && root.full===1; source: active?"Player.qml":""
           onStatusChanged: {
             if(status===Loader.Ready) root.playerBackend="Qt Multimedia loaded"
             else if(status===Loader.Error) { root.playerBackend="Qt Multimedia failed to load"; errorStop.start() }
           }
         }
         Binding { target: playerLoader.item; property: "mediaUrl"; value: root.playerPhase===2 && root.vehicleAllowed===1 && root.full===1 ? root.mediaUrl:""; when: playerLoader.status===Loader.Ready }
         Binding { target: playerLoader.item; property: "allowed"; value: root.playerPhase===2 && root.vehicleAllowed===1 && root.full===1; when: playerLoader.status===Loader.Ready }
         Text { anchors.centerIn: parent; width: parent.width-20; horizontalAlignment: Text.AlignHCenter; color: "white"; wrapMode: Text.WordWrap; font.pixelSize: 22; visible: root.playerPhase!==2 || root.vehicleAllowed!==1; text: "Video locked until a recent unrestricted level-0 vehicle signal is received." }
         Timer { id: errorStop; interval: 1; onTriggered: root.command(6) }
         Timer { running: root.playerPhase!==0 && playerLoader.status===Loader.Ready; interval: 300; repeat: true; onTriggered: if(playerLoader.item) root.lastPlayerStatus=playerLoader.item.info }
       }
       Text { width: parent.width; visible: root.playerPhase!==0 || root.playerResult!==0; text: root.playerBackend+(root.playerPhase===1?" · waiting for permission":root.playerPhase===2?" · playing test":"")+" \n"+root.lastPlayerStatus+" "+root.playerMessage(); color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Rectangle {
         width: parent.width; height: 53; radius: 8; color: "#794332"; visible: root.playerPhase!==0
         Text { anchors.centerIn: parent; text: "Stop playback"; font.pixelSize: 23; color: "white" }
         MouseArea { anchors.fill: parent; onClicked: root.command(0) }
       }
       Text { width: parent.width; text: "Recordings: "+(root.fileState===0?"not tested / waiting":root.fileState===1?"list received":root.fileState===2?"partial list":root.fileState===3?"no supported video paths returned":"request failed")+" · "+root.recordCount+" files shown (max 24)"+(root.fileCode?" · HTTP "+root.fileCode:"")+(root.fileStatus!==-999?" · Camera status "+root.fileStatus:"")+(root.fileError?" · socket "+root.fileError:""); color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Repeater {
         model: root.recordCount
         Rectangle {
           width: panel.width; height: 56; radius: 6; color: "#253b4c"; opacity: root.busy?0.5:1
           Text { anchors.fill: parent; anchors.margins: 12; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight; text: root.recordName(index); color: "white"; font.pixelSize: 21 }
           MouseArea { anchors.fill: parent; enabled: !root.busy; onClicked: root.command(100+index) }
         }
       }
       Rectangle {
         width: parent.width; height: 74; radius: 8; color: directTap.pressed?"#34795d":"#245143"; opacity: root.busy?0.5:1
         Text { anchors.centerIn: parent; text: "Diagnostics · network, files and RTP"; font.pixelSize: 25; color: "white" }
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
       Text { width: parent.width; text: root.busy?(root.phase===7?"Registering: ":root.phase===9?"Waiting for route: ":root.phase===8?"Retrying: ":"Testing: ")+(["HTTP","RTSP","Version API","Stream description","Recording list"][root.step]||"Finishing")+"…":root.phase===4?"Test finished":root.phase===5?"Gateway changed or socket API unavailable":root.phase===6?"Stopped":"Ready"; color: "#b1c8d8"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "HTTP (80): "+root.result(root.httpCode,root.httpError,1)+"\n"+root.permission(root.grant0,root.detail0)+" · "+root.stageLabel(root.stage0)+root.attemptsLabel(root.attempts0,root.first0); color: "white"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "RTSP (554): "+root.result(root.rtspCode,root.rtspError,2)+"\n"+root.permission(root.grant1,root.detail1)+" · "+root.stageLabel(root.stage1)+root.attemptsLabel(root.attempts1,root.first1); color: "white"; font.pixelSize: 23; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "Target: "+(root.targetIp?root.ip(root.targetIp):"—")+" · Local: "+(root.localIp?root.ip(root.localIp):"unknown")+" · Registrations "+root.registrationCount; color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "Novatek version API: "+root.result(root.versionCode,root.versionError,4)+(root.xmlMatch?" · XML match":"")+"\n"+root.permission(root.grant2,root.detail2)+" · "+root.stageLabel(root.stage2)+root.attemptsLabel(root.attempts2,root.first2); color: "white"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "RTSP /novatek/sub: "+root.result(root.describeCode,root.describeError,8)+(root.sdpMatch?" · video SDP":"")+"\n"+root.permission(root.grant3,root.detail3)+" · "+root.stageLabel(root.stage3)+root.attemptsLabel(root.attempts3,root.first3); color: "white"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; text: "Recording list: "+root.result(root.fileCode,root.fileError,16)+" · "+root.permission(root.fileGrant,root.fileGrantDetail)+root.attemptsLabel(root.attempts4,root.first4)+" · files "+root.recordCount; color: "white"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; visible: root.fileCode!==0; text: "List body: "+root.fileBytes+" bytes · FPATH tags: "+root.filePaths+(root.fileStatus!==-999?" · camera status "+root.fileStatus:""); color: "#b1c8d8"; font.pixelSize: 21; wrapMode: Text.WordWrap }
       Text { width: parent.width; visible: root.filePreview.length>0&&root.recordCount===0; text: "List XML sample: "+root.filePreview; textFormat: Text.PlainText; color: "#b1c8d8"; font.pixelSize: 19; wrapMode: Text.WrapAnywhere }
       Text { width: parent.width; text: "Codec: "+(["Unknown","H.264","H.265","JPEG","Other"][root.codec]||"Unknown")+" · SETUP: "+(root.setupCode||"—")+" · PLAY: "+(root.playCode||"—"); color: "white"; font.pixelSize: 22; wrapMode: Text.WordWrap }
       Text { width: parent.width; visible: root.playAttempt>0; text: "PLAY target "+root.playAttempt+"/"+root.playCount+": "+root.playTarget+(root.firstPlayCode?" · first response "+root.firstPlayCode:""); textFormat: Text.PlainText; color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WrapAnywhere }
       Text { width: parent.width; visible: root.playPrefix.length>0; text: "PLAY response prefix (hex): "+root.playPrefix; font.pixelSize: 19; color: "#b1c8d8"; wrapMode: Text.WrapAnywhere }
       Text { width: parent.width; text: root.rtpProof?(root.playEarlyRtp?"RTP video packet received before PLAY acknowledgement":"RTP video packet received"):root.sessionError?(["","Incomplete or oversized RTSP response","Unsupported or missing video track","TCP SETUP rejected or unsupported","PLAY rejected","Unexpected RTP framing","Session timed out","Connection closed or socket failure"][root.sessionError]||"Stream failed")+" (stage "+root.streamStage+")":root.busy&&root.streamStage?"Waiting for video transport…":"RTP video packet not confirmed"; font.pixelSize: 22; color: root.rtpProof?"#72d7a4":"#b1c8d8"; wrapMode: Text.WordWrap }
       Rectangle {
          width: parent.width; height: 58; radius: 8; color: "#794332"; visible: root.busy && root.playerPhase===0
          Text { anchors.centerIn: parent; text: "Stop test"; font.pixelSize: 23; color: "white" }
          MouseArea { anchors.fill: parent; onClicked: root.command(0) }
       }
       Text { width: parent.width; text: "Experimental Qt Multimedia playback; diagnostics remain available. No recording mode changes, deleting, formatting or camera settings."; font.pixelSize: 20; color: "#a6b5c1"; wrapMode: Text.WordWrap }
     }
   }
 }
}
