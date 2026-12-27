import Clutter from 'gi://Clutter';
import Cogl from 'gi://Cogl';
import GLib from 'gi://GLib';
import Gio from 'gi://Gio';
import Meta from 'gi://Meta';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';

export default class LivingWorlds extends Extension {
    enable() {
        this.actors=[];this.frame=0;this.paused=false;this.lastStatus='';this.lastCheck=0;
        this.root=GLib.build_filenamev([GLib.get_user_data_dir(),'livingworlds']);
        this.logPath=GLib.build_filenamev([this.root,'gnome-status.txt']);
        this.cfg=JSON.parse(new TextDecoder().decode(GLib.file_get_contents(GLib.build_filenamev([this.root,'selection.json']))[1]));
        this.framesReported=false;
        try {
            this.image=new Clutter.Image();
            this._rebuild();
            this.monitorId=Main.layoutManager.connect('monitors-changed',()=>{try{this._rebuild();}catch(e){this._error(e);}});
            const m=this.used[0], ratio=this.cfg.dual?32/9:16/9;
            const maxW=this.cfg.dual?5120:3840;
            const physical=(m.scale||1)*m.width*this.used.length;
            this.w=Math.max(32,Math.floor(Math.min(maxW,physical,m.height*(m.scale||1)*ratio)/32)*32);
            this.h=Math.round(this.w/ratio);
            this.cache=GLib.build_filenamev([GLib.get_user_runtime_dir(),'lw-'+GLib.uuid_string_random()]);
            this.child=Gio.Subprocess.new(['/usr/bin/python3','/usr/share/livingworlds/decode.py',this.cfg.path,String(this.w),String(this.h),this.cache],Gio.SubprocessFlags.STDIN_PIPE|Gio.SubprocessFlags.STDOUT_PIPE);
            this.pipe=new Gio.DataInputStream({base_stream:this.child.get_stdout_pipe()});
            this.busy=false;this.paused=false;
            this.timer=GLib.timeout_add(GLib.PRIORITY_DEFAULT,this.cfg.delay,()=>this._tick());
            this._status('STARTING');
        }catch(e){this._error(e);}
    }
    _error(e){this._status('ERROR '+e);logError(e);this.disable();}
    _status(value){if(value===this.lastStatus)return;this.lastStatus=value;try{GLib.file_set_contents(this.logPath,value+'\n');}catch(e){logError(e);}}
    _rebuild(){
        for(const a of this.actors)a.destroy();this.actors=[];
        const group=Main.layoutManager._backgroundGroup;
        if(!group)throw Error('Desktop background group fehlt');
        const list=[...Main.layoutManager.monitors].sort((a,b)=>a.x-b.x);
        let m=Main.layoutManager.primaryMonitor;
        if(!m)return;
        this.used=[m];
        if(this.cfg.dual){
            if(list.length!==2||list[0].x+list[0].width!==list[1].x||list[0].y!==list[1].y||list[0].width!==list[1].width||list[0].height!==list[1].height||list[0].width<=list[0].height){
                this._status('ERROR Panorama benötigt zwei gleiche Monitore nebeneinander');
                throw Error('Panorama nicht verfügbar');
            }
            this.used=list;m=list[0];
        }
        let a=new Clutter.Actor({x:m.x,y:m.y,width:m.width*this.used.length,height:m.height,reactive:false,content:this.image,background_color:new Clutter.Color({red:0,green:0,blue:0,alpha:255}),content_gravity:Clutter.ContentGravity.RESIZE_ASPECT});
        a.set_clip_to_allocation(true);group.add_child(a);this.actors.push(a);
    }
    _covered(){
        if(Main.sessionMode.isLocked||Main.overview.visible||!this.used)return true;
        return this.used.every(m=>this._occupied(m));
    }
    _occupied(m){
        const ws=global.workspace_manager.get_active_workspace();
        for(const a of global.get_window_actors()){
            const w=a.meta_window;
            if(!w||w.minimized||!w.showing_on_its_workspace()||(!w.is_on_all_workspaces()&&w.get_workspace()!==ws)||w.get_window_type()!==Meta.WindowType.NORMAL)continue;
            const r=w.get_frame_rect();
            if(w.is_fullscreen()||w.get_maximized()===Meta.MaximizeFlags.BOTH){if(r.x<=m.x+8&&r.y<=m.y+80&&r.x+r.width>=m.x+m.width-8&&r.y+r.height>=m.y+m.height-80)return true;}
        }
        return false;
    }
    _send(s){this.child.get_stdin_pipe().write_all(new TextEncoder().encode(s+'\n'),null);}
    _tick(){
        try{
            const now=GLib.get_monotonic_time();
            if(now-this.lastCheck>600000){
                this.lastCheck=now;
                const p=this._covered();
                if(p!==this.paused){
                    this.paused=p;
                    if(p){this._send('P');this._status('PAUSED');}
                }
            }
            if(this.busy||this.paused)return GLib.SOURCE_CONTINUE;
            this.busy=true;
            const worker=this.child;
            this._send('F');
            this.pipe.read_line_async(GLib.PRIORITY_DEFAULT,null,(input,res)=>{
                if(worker!==this.child)return;
                try{
                    let [pts]=input.read_line_finish_utf8(res);
                    if(pts===null)throw Error('Decoder beendet');
                    const [ok,b]=GLib.file_get_contents(this.cache);
                    if(!ok||b.length!==this.w*this.h*3)throw Error('Videobild fehlt');
                    this.image.set_data(b,Cogl.PixelFormat.RGB_888,this.w,this.h,this.w*3);
                    this.frame++;this.busy=false;
                    if(this.frame===3||this.frame===15)console.log('LW_FRAME',this.cfg.path,this.w,this.h,this.frame,this.used.length,pts);
                    if(!this.paused&&this.frame>=3)this._status('PLAYING');
                }catch(e){this._error(e);}
            });
            return GLib.SOURCE_CONTINUE;
        }catch(e){this.timer=0;this._error(e);return GLib.SOURCE_REMOVE;}
    }
    disable(){
        if(this.timer){GLib.source_remove(this.timer);this.timer=0;}
        if(this.monitorId){Main.layoutManager.disconnect(this.monitorId);this.monitorId=0;}
        if(this.child){const p=this.child;this.child=null;try{p.force_exit();}catch(e){}}
        if(this.cache)GLib.unlink(this.cache);
        if(!this.lastStatus.startsWith('ERROR'))this._status('STOPPED');
        for(const a of this.actors??[])a.destroy();this.actors=[];this.image=null;
    }
}
