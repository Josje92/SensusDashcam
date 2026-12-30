import QtQuick 2.0
import QtMultimedia 5.0

// Optional backend test. Never import Multimedia from the main diagnostic page.
Item {
    id: view
    property string mediaUrl: ""
    property bool allowed: false
    property string info: "Media status " + media.status + " · State " + media.playbackState + " · Video " + (media.hasVideo?"yes":"no") + " · Position " + media.position + " ms" + (media.errorString?" · "+media.errorString:"")
    MediaPlayer {
        id: media
        source: view.allowed ? view.mediaUrl : ""
        muted: true
        volume: 0
        autoPlay: true
    }
    VideoOutput {
        anchors.fill: parent
        visible: view.allowed
        source: media
        fillMode: VideoOutput.PreserveAspectFit
    }
    onAllowedChanged: if(!allowed) media.stop()
    Component.onDestruction: media.stop()
}
