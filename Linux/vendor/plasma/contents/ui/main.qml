// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Window
import QtMultimedia
import org.kde.plasma.plasmoid
import org.kde.taskmanager 0.1 as TaskManager

WallpaperItem {
    id: root
    anchors.fill: parent
    clip: true
    readonly property int monitorX: Screen.virtualX
    readonly property int monitorY: Screen.virtualY
    property int panel: configuration.Panel
    property int framesSeen: 0
    property bool covered: false
    property bool ready: false
    property bool stopped: configuration.StopRequested
    property string videoPath: configuration.VideoPath
    property string stillPath: configuration.StillPath

    function syncPlayer() {
        if (!ready) return;
        if (stopped || videoPath === "") {
            player.stop();
            if (player.source.toString() !== "") player.source = "";
            return;
        }
        if (player.source.toString() !== videoPath) {
            player.stop();
            framesSeen=0;
            player.source = videoPath;
        }
        if (covered) {
            if (player.playbackState === MediaPlayer.PlayingState) player.pause();
        } else if (player.playbackState !== MediaPlayer.PlayingState) {
            player.play();
        }
    }
    function checkCovered() {
        let c = false;
        let zones = new Set();
        const roles = TaskManager.AbstractTasksModel;
        for (let i=0; i<tasks.count; ++i) {
            const idx=tasks.index(i,0);
            if (!tasks.data(idx,roles.IsWindow) || tasks.data(idx,roles.IsMinimized)) continue;
            if (tasks.data(idx,roles.IsMaximized) || tasks.data(idx,roles.IsFullScreen)) {
                const rect=tasks.data(idx,roles.ScreenGeometry);
                if(!rect || rect.width<=0 || rect.height<=0)continue;
                if(!root.panel) {
                    if(rect.x===root.monitorX && rect.y===root.monitorY){c=true;break;}
                    continue;
                }
                zones.add(rect.x);
                if(zones.size>=2){c=true;break;}
            }
        }
        if (covered !== c) {
            covered=c;
            console.log("LIVINGWORLDS_COVERED", c);
        }
        syncPlayer();
    }
    Rectangle { anchors.fill: parent; color: "black" }
    Image {
        anchors.fill: parent; source: root.stillPath
        fillMode: Image.PreserveAspectFit; asynchronous: true
    }
    VideoOutput {
        id: screen
        x: root.panel===2 ? -root.width : 0
        y: 0
        width: root.width * (root.panel ? 2 : 1)
        height: root.height
        fillMode: VideoOutput.PreserveAspectFit
        visible: !root.stopped && player.hasVideo && player.mediaStatus !== MediaPlayer.InvalidMedia
    }
    Connections {
        target: screen.videoSink
        function onVideoFrameChanged(){
            root.framesSeen++;
            if(root.framesSeen===3 || root.framesSeen===15)
                console.log("LW_FRAME",root.videoPath,root.panel,root.framesSeen,player.position,screen.width,screen.height);
        }
    }
    Timer {
        interval: 1200;running: root.panel>0 && !root.covered && player.playing && player.seekable;repeat:true
        onTriggered: {
            if(player.duration<1000 || root.framesSeen<10)return;
            let target=Date.now()%player.duration;
            let error=Math.abs(target-player.position);
            if(Math.min(error,player.duration-error)>180) player.position=target;
        }
    }
    MediaPlayer {
        id: player
        videoOutput: screen
        loops: MediaPlayer.Infinite
        audioOutput: null
        onPlaybackStateChanged: {
            console.log("LIVINGWORLDS_MEDIA_STATE", playbackState === MediaPlayer.PlayingState ? "PLAYING" : playbackState === MediaPlayer.PausedState ? "PAUSED" : "STOPPED", "position", position);
        }
        onErrorOccurred: (error, errorString) => console.log("LIVINGWORLDS_MEDIA_ERROR", error, errorString)
    }
    TaskManager.VirtualDesktopInfo { id: desktops }
    TaskManager.ActivityInfo { id: activityInfo }
    TaskManager.TasksModel {
        id: tasks
        groupMode: TaskManager.TasksModel.GroupDisabled
        activity: activityInfo.currentActivity
        filterByActivity: true
        filterMinimized: true
        Component.onCompleted: {
            if (tasks.hasOwnProperty("filterByCurrentVirtualDesktop"))
                tasks.filterByCurrentVirtualDesktop = true;
            else {
                tasks.virtualDesktop=Qt.binding(function(){return desktops.currentDesktop;});
                tasks.filterByVirtualDesktop = true;
            }
        }
    }
    Timer { interval: 500; running: root.ready && !root.stopped; repeat: true; onTriggered: root.checkCovered() }
    onStoppedChanged: syncPlayer()
    onVideoPathChanged: syncPlayer()
    Component.onCompleted: {
        ready=true;
        checkCovered();
        console.log("LIVINGWORLDS_READY");
    }
    Component.onDestruction: {
        ready=false;
        player.stop();
        player.source="";
    }
}
