#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-or-later
import sys, json, os, hashlib, subprocess as sp, shutil, tempfile, time, ast, re, fcntl
from pathlib import Path as P
HOME=P.home()
BASE=P(os.environ.get('XDG_DATA_HOME',HOME/'.local/share'))/'livingworlds'
LIB=BASE/'Motive'
APP=P(__file__).resolve().parent
CAT=json.loads((APP/'catalog.json').read_text())
NAMES=['Cover.jpg','Linux.webm']+[q+'_'+l+'.mp4' for l in ['Single','Dual'] for q in ['Laptop','ECO','HQ']]
VP=json.loads((APP/'linux.json').read_text())
VN=['Cover.jpg']+[q+'_'+l+'.webm' for l in ['Single','Dual'] for q in ['Laptop','ECO','HQ']]
UUID='livingworlds@flo.local'
PLUGIN='flo.livingworlds.plasma6'
backup=BASE/'plasma.json'
def read(p,n):
    if not p.is_file() or p.stat().st_size!=n:raise ValueError('Dateigröße falsch. Bitte die Linux-Datei erneut entpacken.')
    with p.open('rb') as f:return f.read(n+1)
def install(p):
    p=P(p)
    if p.suffix.lower()!='.lworld' or not p.is_file():raise ValueError('Bitte eine lokale .lworld-Datei auswählen.')
    with p.open('rb') as f:header=f.read(9)
    if len(header)!=9 or header[:8] !=b'LWLINX02' or str(header[-1]) not in CAT:raise ValueError('Unbekannte Motivdatei.')
    native=header[:8]==b'LWLINX02';c=(VP if native else CAT)[str(header[-1])];n=9+sum(c['sizes'])
    b=read(p,n)
    if hashlib.sha256(b).hexdigest()!=c['sha']:raise ValueError('Prüfsumme falsch. Bitte Originaldateien verwenden.')
    LIB.mkdir(parents=True,exist_ok=True)
    dst=LIB/(c['folder']+('_VP9' if native else ''))
    if dst.is_symlink():raise ValueError('Ungültiger Zielordner.')
    existing=dst.exists()
    with tempfile.TemporaryDirectory(dir=LIB,prefix='.import-') as name:
        tmp=P(name)/'data';tmp.mkdir();off=9
        for key,length in zip(VN if native else NAMES,c['sizes']):
            chunk=b[off:off+length];off+=length
            if existing:
                if read(dst/key,length)!=chunk:raise ValueError('Abweichende lokale Datei. Kein Überschreiben.')
            else:(tmp/key).write_bytes(chunk)
        if not existing:tmp.rename(dst)
    return dst
def run(args,check=True,timeout=30):
    r=sp.run(args,capture_output=True,text=True,timeout=timeout)
    if check and r.returncode:raise RuntimeError((r.stderr or r.stdout or args[0])[:320])
    return r
def desktop():
    return 'kde' if any(x in os.getenv('XDG_CURRENT_DESKTOP','').lower() for x in ('kde','plasma')) else 'gnome'
def dialog(kind,msg,items=None):
    if desktop()=='kde' and shutil.which('kdialog'):
        cmd=['kdialog','--title','Living Worlds']+(['--menu',msg]+[s for item in items for s in item] if items else ['--'+{'ask':'yesno','error':'error','info':'msgbox'}[kind],msg])
    elif shutil.which('zenity'):
        cmd=['zenity','--title=Living Worlds','--no-markup','--text='+msg]+(['--list','--width=500','--height=470','--column=ID','--column=Motiv','--hide-column=1','--print-column=1']+[s for item in items for s in item] if items else ['--'+{'ask':'question','error':'error','info':'info'}[kind]])
    else:raise RuntimeError('Zenity oder KDialog fehlt.')
    r=run(cmd,False,None)
    return r.stdout.strip() if items else r.returncode==0
def apply_plasma_script(js):
    r=run(["gdbus","call","--session","--dest","org.kde.plasmashell","--object-path","/PlasmaShell","--method","org.kde.PlasmaShell.evaluateScript",json.dumps(js,ensure_ascii=False)],timeout=30)
    try:return ast.literal_eval(r.stdout.strip())[0]
    except (ValueError,SyntaxError,IndexError,TypeError):
        raise RuntimeError("Plasma-Skriptantwort nicht lesbar: "+r.stdout[:300])
def monitors():
    result=apply_plasma_script("""var out=[];
    for (var i=0;i<screenCount;i++){
      var d=desktopForScreen(i); if (!d) throw new Error('Desktop missing');
      var p=d.wallpaperPlugin; d.currentConfigGroup=['Wallpaper',p,'General'];
      var cfg={}, keys=d.configKeys;
      for(var j=0;j<keys.length;j++)cfg[keys[j]]=d.readConfig(keys[j]);
      out.push({id:d.id,plugin:p,config:cfg,rect:screenGeometry(i)});
    }print(JSON.stringify(out));""")
    return json.loads(result.strip())
def changes(entries):
    if not entries:return
    code="""var a="""+json.dumps(entries,ensure_ascii=True)+""";
    for (var i=0;i<a.length;i++){
      var e=a[i],d=desktopById(e.id); if(!d)throw new Error('Desktop missing');
      d.wallpaperPlugin=e.plugin;d.currentConfigGroup=['Wallpaper',e.plugin,'General'];
      var cfg=e.config;
      for(var k in cfg)if(Object.prototype.hasOwnProperty.call(cfg,k))d.writeConfig(k,cfg[k]);
      d.reloadConfig();
    }print('LW_OK');"""
    if 'LW_OK' not in apply_plasma_script(code):raise RuntimeError('Plasma hat die Änderung nicht bestätigt.')
def pick(items,dual):
    if not items:raise RuntimeError('Kein Desktop gefunden.')
    if not dual:return items[:1]
    items=sorted(items,key=lambda m:m['rect']['x'])
    if len(items)!=2:raise ValueError('Für Panorama sind genau zwei Monitore nötig.')
    a,b=[m['rect'] for m in items]
    if not (a['width']==b['width'] and a['height']==b['height'] and a['width']>a['height'] and a['y']==b['y'] and a['x']+a['width']==b['x']):raise ValueError('Bitte zwei gleich große Querformat-Monitore bündig nebeneinander anordnen.')
    return items
def save(p,v):
    tmp=p.with_suffix('.tmp')
    tmp.write_text(json.dumps(v));tmp.replace(p)
def original(e):
    cfg=dict(e['config']);default=P('/usr/share/wallpapers/default.png')
    if e['plugin']=='org.kde.image' and not cfg.get('Image') and default.is_file():cfg['Image']=default.as_uri()
    return dict(id=e['id'],plugin=e['plugin'],config=cfg)
def gnome_enabled(on):
    for k in (['disabled-extensions','enabled-extensions'] if on else ['enabled-extensions']):
        s=run(['gsettings','get','org.gnome.shell',k]).stdout.strip()
        current=ast.literal_eval(s.replace('@as ','',1))
        v=[x for x in current if x!=UUID]
        if on and k=='enabled-extensions':v.append(UUID)
        if current!=v:run(['gsettings','set','org.gnome.shell',k,repr(v)])
    if not on and UUID in current:
        status=BASE/'gnome-status.txt'
        for _ in range(360):
            try:state=status.read_text().strip()
            except FileNotFoundError:return
            if state=='STOPPED' or state.startswith('ERROR'):return
            time.sleep(.25)
        raise RuntimeError('GNOME hat den vorherigen Hintergrund noch nicht beendet. Bitte neu anmelden.')
def restore():
    if desktop()!='kde':
        gnome_enabled(False);return
    if not backup.exists():return
    old=json.loads(backup.read_text());old=old if isinstance(old,list) else [old]
    now={e['id']:e for e in monitors()}
    if not all(e['id'] in now for e in old):raise RuntimeError('Vorherige Bildschirme wieder anschließen und ursprüngliche Aktivität öffnen.')
    todo=[original(e) for e in old if now[e['id']]['plugin']==PLUGIN]
    changes([dict(id=e['id'],plugin=PLUGIN,config={'StopRequested':True}) for e in todo])
    time.sleep(.6);changes(todo);time.sleep(.6)
    check={e['id']:e['plugin'] for e in monitors()}
    if any(check.get(e['id'])!=e['plugin'] for e in todo):raise RuntimeError('Wiederherstellung nicht bestätigt.')
    backup.unlink()
def apply(d,q,dual):
    if q not in ('Laptop','ECO','HQ'):raise ValueError('Profil unbekannt.')
    BASE.mkdir(parents=True,exist_ok=True)
    name=q+('_Dual' if dual else '_Single')
    video=d/(name+'.webm')
    if not video.is_file():
        video=d/('Linux.webm' if name=='Laptop_Single' else name+'.mp4')
    if not video.is_file():raise RuntimeError('Profil fehlt. Linux-Motiv neu importieren.')
    if desktop()=='kde':
        items=monitors();targets=pick(items,dual);ids=[e['id'] for e in targets]
        saved=json.loads(backup.read_text()) if backup.exists() else []
        if isinstance(saved,dict):saved=[saved]
        if saved and sorted(ids)!=sorted(e['id'] for e in saved):
            restore();targets=pick(monitors(),dual);saved=[]
        prior={e['id']:e for e in saved}
        for e in targets:
            if e['plugin']!=PLUGIN:prior[e['id']]=e
            if e['id'] not in prior:raise RuntimeError('Unbekannter vorheriger Hintergrund. In Plasma zuerst ein Standbild wählen.')
        save(backup,list(prior.values()))
        changes([dict(id=e['id'],plugin=PLUGIN,config=dict(VideoPath=video.as_uri(),StillPath=(d/'Cover.jpg').as_uri(),Panel=i+1 if dual else 0,StopRequested=False)) for i,e in enumerate(targets)])
        state={e['id']:e for e in monitors()}
        if not all(state[j]['plugin']==PLUGIN for j in ids):raise RuntimeError('Plasma hat das Motiv nicht bestätigt. Bitte zurücksetzen.')
    else:
        if run(['gsettings','get','org.gnome.shell','disable-user-extensions']).stdout.strip()=='true':raise RuntimeError('GNOME-Benutzererweiterungen sind deaktiviert.')
        gnome_enabled(False)
        status=BASE/'gnome-status.txt'
        save(BASE/'selection.json',dict(path=str(video),dual=dual,delay={'Laptop':67,'ECO':50,'HQ':33 if d.name=='Aurora' else 50}[q]))
        status.unlink(missing_ok=True)
        gnome_enabled(True)
        for tick in range(360):
            time.sleep(.25)
            txt=status.read_text().strip() if status.exists() else ''
            if txt in ('PLAYING','PAUSED'):return
            if txt.startswith('ERROR') or (tick>=119 and txt!='STARTING'):break
        gnome_enabled(False)
        raise RuntimeError(txt if txt.startswith('ERROR') else 'Keine Wiedergabe bestätigt. Neu anmelden und Linux-Motiv prüfen.')
def main():
    BASE.mkdir(parents=True,exist_ok=True)
    with (BASE/'import.lock').open('a') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX)
        if len(sys.argv)>1:
            d=install(sys.argv[1])
            if not dialog('ask',d.name[3:].replace('_VP9','').replace('_',' ')+' importiert. Jetzt verwenden?'):return
        else:
            library={'demo':APP/'Aurora'}
            for i,c in CAT.items():
                for suffix in ('_VP9',''):
                    p=LIB/(c['folder']+suffix)
                    if (p/'Cover.jpg').exists():library[i]=p;break
            choices=[(k,'Aurora  ·  Demo' if k=='demo' else CAT[k]['folder'][3:].replace('_',' ')) for k in library]
            key=dialog('menu','Living Worlds  ·  Motiv wählen',choices+[('stop','Vorherigen Hintergrund wiederherstellen')])
            if not key:return
            if key=='stop':restore();return
            d=library[key]
        q=dialog('menu','Qualitätsstufe wählen',[('Laptop','Laptop  ·  15 fps'),('ECO','ECO  ·  20 fps'),('HQ','HQ  ·  höchste Auflösung')])
        if not q:return
        m=dialog('menu','Bildschirm wählen',[('one','Ein Bildschirm'),('both','Panorama über zwei Monitore')])
        if m:apply(d,q,m=='both')
if __name__=='__main__':
    try:main()
    except Exception as e:
        print(e,file=sys.stderr);dialog('error',str(e));sys.exit(1)
