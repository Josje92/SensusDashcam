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
 property int vehicleEvents: 0; property int vehicleAge: -1; property int vehicleAttempts: 0
 property int vehicleOther: 0; property int vehicleGone: 0; property int vehicleSlot: -1; property int vehicleWorker: 0
 property int nativeBusy: 0; property int nativeStage: 0; property int nativeError: 0; property int nativeBytes: 0; property int nativePackets: 0; property int nativeDrops: 0; property int nativeCodec: 0; property int nativeUnits: 0; property int nativeHttp: 0; property int nativeRtsp: 0; property int nativeSetup: 0; property int nativePlay: 0
 property int freeKiB: -1; property int minFreeKiB: 0; property int freeDropKiB: 0
 property string localClipPath: ""; property int clipFrames: 0; property int clipBytes: 0; property int clipIoError: 0
 property int hevcProbe: 0; property int hevcKeys: 0; property int hevcDepth: 0; property int hevcProfile: 0
 property bool showPlayerStatus: false
 onPlayerPhaseChanged: { if(playerPhase===1) { showPlayerStatus=true; lastPlayerStatus="" } }
 property int decoderStage: 0; property int decoderError: 0; property int decoderFrames: 0; property int decoderFed: 0; property int decoderWidth: 0; property int decoderHeight: 0
 property string nativeFrame: ""
 function nativeStatus() {
   var code=nativeError>>>0
   var msg="Native "+(nativeHttp?"HTTP "+nativeHttp:"RTSP "+(nativeRtsp||"—")+" / SETUP "+(nativeSetup||"—")+" / PLAY "+(nativePlay||"—"))+" · "+Math.floor(nativeBytes/1024)+" KiB · packets "+nativePackets
   msg+="\nCodec: "+(nativeCodec===1?"H.264":nativeCodec===2?"H.265 / HEVC":"unknown")+" · decoder "+decoderStage+" · fed "+decoderFed+" · frames "+decoderFrames+(decoderWidth?" · "+decoderWidth+"×"+decoderHeight:"")
   if(nativeCodec===2)msg+="\nHEVC keyframes: "+hevcKeys+(hevcDepth?" · "+hevcDepth+"-bit":"")+(clipFrames?" · local MP4: "+clipFrames+" frames / "+Math.floor(clipBytes/1024)+" KiB":"")
   if(code===0xeeee0027) msg+="\n"+(nativeCodec===2?"No usable HEVC preview could be built.":"Unsupported video codec.")
   else if(code===0xeeee002d) msg+="\nLocal preview write error "+clipIoError
   else if(code) msg+="\nNetwork error 0x"+code.toString(16)
   if(decoderError)msg+="\nDecoder error 0x"+(decoderError>>>0).toString(16)+((decoderError>>>0)===0xeeee0014?" (resolution unsupported)":"")
   if(freeKiB>=0) msg+="\nSystem RAM (MiB) · free "+(freeKiB/1024).toFixed(1)+" · min "+(minFreeKiB/1024).toFixed(1)+" · max drop "+(freeDropKiB/1024).toFixed(1)
   return msg
 }
 property int playerTest: 0; property int playerManual: 0; property int pictureAllowed: 0
 property int pendingPlayback: -1
 onFullChanged: if(full!==1) { pendingPlayback=-1; showPlayerStatus=false }
 onVehicleAllowedChanged: if(vehicleAllowed!==-1) pendingPlayback=-1
 onVehicleEventsChanged: if(vehicleEvents!==0) pendingPlayback=-1
 onVehicleGoneChanged: if(vehicleGone!==0) pendingPlayback=-1
 function requestPlayback(n) { if(vehicleAllowed===-1&&vehicleEvents===0&&vehicleGone===0) pendingPlayback=n; else command(n) }
 function confirmParked() { var n=pendingPlayback; pendingPlayback=-1; if(full===1&&vehicleAllowed===-1&&vehicleEvents===0&&vehicleGone===0&&!busy&&!fwActive) command(n===4?20:n+2000) }
 property bool showDiagnostics: false
 property int playerPhase: 0; property int playerResult: 0; property int playerGrant: 0
 property string mediaUrl: ""; property string lastPlayerStatus: ""; property string playerBackend: "Not tested"
 property int fileCode: 0; property int fileError: 0; property int fileState: 0; property int fileStatus: -999; property int fileGrant: 0; property int recordCount: 0
 property int fileBytes: 0; property int filePaths: 0; property string filePreview: ""
 property int recordTotal: 0; property int recordReset: 0; property int recordItemIndex: 0; property int recordItemRevision: 0
 property string recordItemName: ""
 property int thumbBusy: 0; property int thumbFound: 0; property int thumbTried: 0; property int thumbResult: 0; property int thumbHttp: 0
 property int thumbClear: 0; property int thumbRevision: 0; property int thumbIndex: 0; property string thumbData: ""
 ListModel { id: fileModel }
 onRecordResetChanged: fileModel.clear()
 onRecordItemRevisionChanged: {
   if(recordItemIndex===fileModel.count) fileModel.append({"fileName":recordItemName,"thumbUrl":""})
   else if(recordItemIndex<fileModel.count) fileModel.setProperty(recordItemIndex,"fileName",recordItemName)
 }
 onThumbClearChanged: { for(var i=0;i<fileModel.count;i++) fileModel.setProperty(i,"thumbUrl","") }
 onThumbRevisionChanged: if(thumbIndex<fileModel.count) fileModel.setProperty(thumbIndex,"thumbUrl",thumbData)
 function recordName(i) { return i<fileModel.count?fileModel.get(i).fileName:"" }
 function playerMessage() { return ["", "Stopped", "", "Video stopped: vehicle permission lost or app hidden.", "Playback test ended (15 s).", "Qt Multimedia module unavailable.", "Temporary camera access failed.", "No recent parked vehicle signal received.", "Native media test finished."][playerResult]||"" }
 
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
 property bool networkBusy: (phase >= 1 && phase <= 3) || phase===7 || phase===8 || phase===9
 property bool busy: networkBusy || playerPhase!==0 || nativeBusy===1 || thumbBusy===1
 function recordTitle(i) { var n=recordName(i); return /^[0-9]{14}/.test(n) ? n.slice(6,8)+"-"+n.slice(4,6)+"-"+n.slice(0,4)+"\n"+n.slice(8,10)+":"+n.slice(10,12)+":"+n.slice(12,14) : n }
 function recordSuffix(i) { var n=recordName(i); return /^[0-9]{14}/.test(n) ? n.slice(15) : "" }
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
       Row {
         width: panel.width; spacing: 12
         Text { text: "Dashcam"; font.pixelSize: 34; font.bold: true; color: "white" }
         Text { text: "0.1.20"; font.pixelSize: 19; color: "#9bb2c3"; anchors.verticalCenter: parent.verticalCenter }
       }
       Text { width: panel.width; text: "Parked only · Connect Sensus to Mangoal Wi-Fi."; font.pixelSize: 20; wrapMode: Text.WordWrap; color: "#b1c8d8" }
       Row {
         width: panel.width; spacing: 10
         Rectangle {
           width: (panel.width-10)/2; height: 72; radius: 8; color: "#24776c"; opacity: root.busy||root.fwActive?0.5:1
           Text { anchors.centerIn: parent; text: "Live View"; font.pixelSize: 26; color: "white" }
           MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive; onClicked: root.requestPlayback(4) }
         }
         Rectangle {
           width: (panel.width-10)/2; height: 72; radius: 8; color: "#336b9e"; opacity: root.busy||root.fwActive?0.5:1
           Text { anchors.centerIn: parent; text: "Recordings"; font.pixelSize: 26; color: "white" }
           MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive; onClicked: root.command(5) }
         }
       }
       Text { width: panel.width; text: root.vehicleAllowed===1?"Vehicle: parked signal confirmed":root.vehicleAllowed===0?"Vehicle: video restricted":root.playerManual===1?"Vehicle: parked confirmed for this test":"Vehicle: no recent parked signal"; color: root.vehicleAllowed===1?"#72d7a4":"#e8bc78"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Rectangle {
         width: panel.width; height: root.playerPhase>=2&&root.playerTest===0&&root.pictureAllowed===1?Math.round(width*0.5625):76
         visible: root.playerPhase!==0 || (root.showPlayerStatus && root.playerResult===8); color: "#080e13"; radius: 6; clip: true
         Text { anchors.centerIn: parent; width: parent.width-20; visible: root.playerPhase===1 || root.playerTest===1; text: root.playerTest===1?"Silent media test · no picture or audio":"Waiting for a confirmed parked signal…"; color: "#e8bc78"; font.pixelSize: 21; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter }
         Text { anchors.centerIn: parent; width: parent.width-20; visible: root.playerPhase===0&&root.playerResult===8; text: root.nativeCodec===2?"HEVC preview ended or could not start":root.decoderFrames>0?"Playback finished":"Unable to play this recording"; color: "#e8bc78"; font.pixelSize: 22; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter }
         Loader {
           id: localPlayer; anchors.fill: parent
           active: root.playerPhase===3 && root.full===1 && (root.playerTest===1 || root.pictureAllowed===1) && root.localClipPath.length>0
           source: root.playerTest===1?"SilentTest.qml":"Player.qml"
           onLoaded: { var p=root.localClipPath.split("\\").join("/"); item.mediaUrl=encodeURI("file://"+(p.charAt(0)==="/"?p:"/"+p)); item.allowed=true; root.lastPlayerStatus=item.info }
           onStatusChanged: if(status===Loader.Error) root.lastPlayerStatus="Qt Multimedia module unavailable"
         }
         Connections { target: localPlayer.item; onInfoChanged: if(localPlayer.item) root.lastPlayerStatus=localPlayer.item.info }
         Item {
           id: preview; anchors.fill: parent
           property bool allowed: root.playerPhase===2 && root.playerTest===0 && root.pictureAllowed===1 && root.full===1
           property int front: -1; property int pending: -1; property string latest: ""
           function reset() { front=-1; pending=-1; latest=""; imageA.source=""; imageB.source="" }
           function queue(u) { if(!allowed||!u.length)return; latest=u; pump() }
           function pump() {
             if(!allowed||pending!==-1||!latest.length)return
             var i=front===0?1:0; var img=i===0?imageA:imageB; var next=latest; latest=""; pending=i
             img.source=next
             if(pending===i&&(img.status===Image.Ready||img.status===Image.Error)) finished(i)
           }
           function finished(i) {
             if(!allowed||pending!==i)return
             var img=i===0?imageA:imageB
             if(img.status===Image.Ready){front=i;pending=-1;pump()}
             else if(img.status===Image.Error){pending=-1;pump()}
           }
           onAllowedChanged: { if(allowed) queue(root.nativeFrame); else reset() }
           Connections { target: root; onNativeFrameChanged: preview.queue(root.nativeFrame) }
           Image {
             id: imageA; anchors.fill: parent; visible: preview.allowed&&preview.front===0; fillMode: Image.PreserveAspectFit; cache: false; asynchronous: true
             onStatusChanged: preview.finished(0)
           }
           Image {
             id: imageB; anchors.fill: parent; visible: preview.allowed&&preview.front===1; fillMode: Image.PreserveAspectFit; cache: false; asynchronous: true
             onStatusChanged: preview.finished(1)
           }
           Text { anchors.centerIn: parent; width: parent.width-20; visible: preview.allowed&&preview.front<0; text: root.decoderFrames>0?"Frame decoded · preparing preview":"Receiving video…"; color: "#b1c8d8"; font.pixelSize: 22; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter }
         }
       }
       Text { width: panel.width; visible: root.playerPhase!==0 || (root.showPlayerStatus&&root.playerResult!==0); text: root.playerPhase===1?(root.playerTest===1?"Preparing test…":"Video remains locked while the vehicle status is unknown."):(root.playerPhase>=2?root.playerBackend+"\n"+root.nativeStatus()+(root.lastPlayerStatus?"\n"+root.lastPlayerStatus:""):root.playerMessage()+"\n"+root.nativeStatus()+(root.lastPlayerStatus?"\n"+root.lastPlayerStatus:"")); color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       Rectangle {
         width: panel.width; height: 60; radius: 8; color: "#9c5145"; visible: root.playerPhase!==0 || root.networkBusy || root.thumbBusy===1 || (root.showPlayerStatus&&root.playerResult===8)
         Text { anchors.centerIn: parent; text: root.playerPhase!==0?"Stop playback":root.thumbBusy===1?"Stop loading thumbnails":root.networkBusy?"Stop test":"Close player"; font.pixelSize: 23; color: "white" }
         MouseArea { anchors.fill: parent; onClicked: { if(root.playerPhase===0&&!root.networkBusy&&root.thumbBusy!==1) root.showPlayerStatus=false; else root.command(0) } }
       }
       Text { width: panel.width; text: root.recordCount>0?"Recordings · "+root.recordCount+" of "+root.recordTotal:root.networkBusy?"Reading camera…":root.fileCode||root.fileError?"Recordings · "+root.result(root.fileCode,root.fileError,16):"Recordings · tap to load"; color: "#d5e0e8"; font.pixelSize: 22; font.bold: true; wrapMode: Text.WordWrap }
       Text { width: panel.width; visible: root.thumbBusy===1||root.thumbTried>0; text: root.thumbBusy===1?"Loading thumbnails · "+root.thumbFound+" ready":root.thumbFound>0?"Thumbnails · "+root.thumbFound+" ready":root.thumbResult===2?"No JPEG returned by camera preview endpoints":""; color: "#9eb8ce"; font.pixelSize: 18; wrapMode: Text.WordWrap }
       Grid {
         id: recordsGrid; width: panel.width; columns: 4; spacing: 8
         Repeater {
           model: fileModel
           Rectangle {
             width: Math.floor((recordsGrid.width-3*recordsGrid.spacing)/4); height: 151; radius: 7; color: "#254965"; opacity: root.playerPhase!==0?0.5:1; clip: true
             Column {
               anchors.centerIn: parent; width: parent.width-10; spacing: 4
               Rectangle {
                 width: parent.width; height: 68; radius: 4; color: "#162a3b"; clip: true
                 Image { id: tileImage; anchors.fill: parent; source: thumbUrl; fillMode: Image.PreserveAspectCrop; asynchronous: true; cache: false }
                 Text { anchors.centerIn: parent; visible: tileImage.status!==Image.Ready; text: "▶"; color: "#b0d7f0"; font.pixelSize: 21 }
               }
               Text { width: parent.width; text: root.recordTitle(index); textFormat: Text.PlainText; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WrapAnywhere; color: "white"; font.pixelSize: 18 }
               Text { width: parent.width; text: root.recordSuffix(index); textFormat: Text.PlainText; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight; color: "#9eb8ce"; font.pixelSize: 14 }
             }
             MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive; onClicked: root.requestPlayback(1000+index) }
           }
         }
       }
       Rectangle {
         width: panel.width; height: 62; radius: 7; color: "#336b9e"; visible: root.recordCount<root.recordTotal; opacity: root.busy||root.fwActive?0.5:1
         Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 23; text: "Load more · "+Math.min(24,root.recordTotal-root.recordCount)+" older" }
         MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive; onClicked: root.command(21) }
       }
       Rectangle {
         width: panel.width; height: 55; radius: 7; color: "#22333e"
         Text { anchors.centerIn: parent; text: root.showDiagnostics?"Diagnostics  ▴":"Diagnostics  ▾"; font.pixelSize: 21; color: "#b1c8d8" }
         MouseArea { anchors.fill: parent; onClicked: root.showDiagnostics=!root.showDiagnostics }
       }
       Column {
         width: panel.width; spacing: 10; visible: root.showDiagnostics
         Text { width: parent.width; text: "Vehicle callback: "+(root.vehicleRegistered===1?"registered":root.vehicleRegistered===-1?"failed":"not registered")+" · attempts "+root.vehicleAttempts+" · events "+root.vehicleEvents+" · other "+root.vehicleOther+" · gone "+root.vehicleGone+"\nWorker "+(root.vehicleWorker===1?"running":root.vehicleWorker===-1?"failed":"starting")+" · Last slot "+root.vehicleSlot+"\nLevel "+root.vehicleLevel+" · Restriction "+root.vehicleRestricted+" · Last event "+(root.vehicleAge<0?"never":Math.floor(root.vehicleAge/1000)+" s ago"); color: "#e8bc78"; font.pixelSize: 20; wrapMode: Text.WordWrap }
         Rectangle {
           width: parent.width; height: 58; radius: 7; color: "#245143"; opacity: root.busy||root.fwActive?0.5:1
           Text { anchors.centerIn: parent; text: "Run camera test"; color: "white"; font.pixelSize: 22 }
           MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive; onClicked: root.command(8) }
         }
         Row {
           width: parent.width; spacing: 8
           Rectangle {
             width: (panel.width-8)/2; height: 58; radius: 7; color: "#254965"; opacity: root.busy||root.fwActive?0.5:1
             Text { anchors.centerIn: parent; text: "Test live media"; color: "white"; font.pixelSize: 21 }
             MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive; onClicked: root.command(9) }
           }
           Rectangle {
             width: (panel.width-8)/2; height: 58; radius: 7; color: "#254965"; opacity: root.busy||root.fwActive||!root.recordCount?0.5:1
             Text { anchors.centerIn: parent; text: "Test first recording"; color: "white"; font.pixelSize: 21 }
             MouseArea { anchors.fill: parent; enabled: !root.busy&&!root.fwActive&&root.recordCount>0; onClicked: root.command(19) }
           }
         }
         Text { width: parent.width; text: "Silent native tests run for 15 s without visible output. Decoder frame count proves a decoded frame; preview rendering is separate."; color: "#9eb8ce"; font.pixelSize: 18; wrapMode: Text.WordWrap }
         Text { width: parent.width; text: "Temporary outbound TCP 80/554 to 192.168.1.254 only. Access closes after test, stop or leaving view."; color: "#9eb8ce"; font.pixelSize: 18; wrapMode: Text.WordWrap }
         Text { width: parent.width; text: "Firewall: "+root.fwVerified+"/2 verified · "+(root.fwActive?"session open":"session closed")+(root.fwCode?" · error 0x"+(root.fwCode>>>0).toString(16):"")+(root.fwCloseCode?" · cleanup retry 0x"+(root.fwCloseCode>>>0).toString(16):""); color: root.fwCode||root.fwCloseCode?"#e8bc78":"#72d7a4"; font.pixelSize: 20; wrapMode: Text.WordWrap }
         Text { width: parent.width; text: "HTTP: "+root.result(root.httpCode,root.httpError,1)+"\nRTSP: "+root.result(root.rtspCode,root.rtspError,2)+"\nNovatek: "+root.result(root.versionCode,root.versionError,4)+"\nSDP: "+root.result(root.describeCode,root.describeError,8)+"\nFiles: "+root.result(root.fileCode,root.fileError,16)+" · "+root.filePaths+" FPATH tags"; color: "white"; font.pixelSize: 20; wrapMode: Text.WordWrap }
         Text { width: parent.width; text: "Thumbnail HTTP "+(root.thumbHttp||"—")+" · "+root.thumbFound+"/"+root.thumbTried+" JPEGs\nCodec: "+(["Unknown","H.264","H.265","JPEG","Other"][root.codec]||"Unknown")+" · SETUP "+(root.setupCode||"—")+" · PLAY "+(root.playCode||"—")+"\n"+(root.rtpProof?"RTP packet received":"RTP packet not confirmed")+" · Stage "+root.streamStage; color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
         Text { width: parent.width; visible: root.playTarget.length>0; text: "PLAY target: "+root.playTarget+"\nResponse prefix: "+root.playPrefix; textFormat: Text.PlainText; color: "#9eb8ce"; font.pixelSize: 18; wrapMode: Text.WrapAnywhere }
         Text { width: parent.width; visible: root.nativeStage>0; text: root.nativeStatus(); color: "#b1c8d8"; font.pixelSize: 20; wrapMode: Text.WordWrap }
       }
     }
   }
   Rectangle {
     anchors.fill: parent; visible: root.full===1&&root.pendingPlayback>=0; color: "#b0000000"; z: 10
     MouseArea { anchors.fill: parent }
     Rectangle {
       anchors.centerIn: parent; width: Math.min(parent.width-52,520); height: 190; radius: 12; color: "#233b4d"
       Text { anchors.horizontalCenter: parent.horizontalCenter; y: 30; text: "Car parked?"; font.pixelSize: 34; font.bold: true; color: "white" }
       Row {
         anchors.horizontalCenter: parent.horizontalCenter; y: 100; spacing: 12
         Rectangle {
           width: 200; height: 64; radius: 8; color: "#34516a"
           Text { anchors.centerIn: parent; text: "Cancel"; font.pixelSize: 25; color: "white" }
           MouseArea { anchors.fill: parent; onClicked: root.pendingPlayback=-1 }
         }
         Rectangle {
           width: 200; height: 64; radius: 8; color: "#24776c"
           Text { anchors.centerIn: parent; text: "Yes, parked"; font.pixelSize: 25; color: "white" }
           MouseArea { anchors.fill: parent; onClicked: root.confirmParked() }
         }
       }
     }
   }
 }
}


