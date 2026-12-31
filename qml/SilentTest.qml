import QtQuick 2.0
import QtMultimedia 5.0

// No VideoOutput or surface is attached; no images or audio are presented.
Item {
    id: view
    property string mediaUrl: ""
    property bool allowed: false
    property int maxPosition: 0
    property bool sawVideo: false
    property string info: "Media status " + media.status + " · State " + media.playbackState + " · Video track " + (sawVideo?"yes":"no") + " · Max position " + maxPosition + " ms" + (media.errorString?" · "+media.errorString:"")
    MediaPlayer {
        id: media
        source: view.allowed ? view.mediaUrl : ""
        muted: true
        volume: 0
        autoPlay: true
        onPositionChanged: if(position>view.maxPosition) view.maxPosition=position
        onHasVideoChanged: if(hasVideo) view.sawVideo=true
    }
    onAllowedChanged: if(!allowed) media.stop()
    Component.onDestruction: media.stop()
}
