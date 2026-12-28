// SPDX-License-Identifier: GPL-2.0-or-later
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <objbase.h>
#include <shellapi.h>
#include <wtsapi32.h>
#include <dwmapi.h>
#include <mfplay.h>
#include <gdiplus.h>
#include <memory>
#include <atomic>
#include "policy.h"
#include "import.h"
#include <commdlg.h>
#include <shlobj.h>
using namespace std;
using namespace Gdiplus;
using lw::Box;
constexpr UINT TRAY=WM_APP+10, MEDIA=WM_APP+11, FAILED_MEDIA=WM_APP+12;
constexpr wchar_t CLASS[]=L"LivingWorlds.Player.120";
HWND ui,wall,host; HINSTANCE instance;
struct Scene{wstring path,name;unique_ptr<Bitmap> cover;};
vector<Scene> scenes;
wstring base,status=L"Motiv auswählen und starten",current;
vector<Box> screens; Box primary,area;
int selected=0,quality=1,layout=0,activeQuality=1,activeIndex=-1,activeLayout=0,first=0;
bool dual=false,manual=false,locked=false,dark=false,wasPaused=false,batteryPause=true,ready=false,playing=false,tray=false;
UINT gen=0,taskCreated; ULONGLONG deadline=0;
IMFPMediaPlayer* player=nullptr;
NOTIFYICONDATAW ni{};
using CreateFn=decltype(&MFPCreateMediaPlayer);
CreateFn createPlayer;
void paint(){if(ui)InvalidateRect(ui,nullptr,FALSE);}
void show(){ShowWindow(ui,SW_RESTORE);ShowWindow(ui,SW_SHOW);SetForegroundWindow(ui);paint();}
void info(wstring s){status=s;if(ui)SetWindowTextW(ui,(L"Living Worlds 1.3.0   |   "+status).c_str());paint();}
bool exists(const wstring &f){auto a=GetFileAttributesW(f.c_str());return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);}
wstring demo;
void scan(){
 scenes.clear();WIN32_FIND_DATAW f;HANDLE h=FindFirstFileW((base+L"Motive\\*").c_str(),&f);
 if(h!=INVALID_HANDLE_VALUE){
 do{
  wstring n=f.cFileName;
  if(n[0]=='.'||!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))continue;
  wstring dir=base+L"Motive\\"+n+L"\\";
  if(!exists(dir+L"ECO_Single.mp4"))continue;
  if(n.size()>3&&n[2]=='_')n=n.substr(3);
  replace(n.begin(),n.end(),L'_',L' ');
  scenes.push_back({dir,n,unique_ptr<Bitmap>(Bitmap::FromFile((dir+L"Cover.jpg").c_str()))});
 }while(FindNextFileW(h,&f));
 FindClose(h);}
 if(exists(demo+L"ECO_Single.mp4"))scenes.push_back({demo,L"Aurora  /  Demo",unique_ptr<Bitmap>(Bitmap::FromFile((demo+L"Cover.jpg").c_str()))});
 sort(scenes.begin(),scenes.end(),[](auto&a,auto&b){if(a.path==demo||b.path==demo)return b.path==demo&&a.path!=demo;return a.path<b.path;});
}
BOOL CALLBACK monitor(HMONITOR m,HDC,LPRECT,LPARAM){
 MONITORINFO mi{sizeof(mi)};if(GetMonitorInfoW(m,&mi)){auto r=mi.rcMonitor;Box b{r.left,r.top,r.right,r.bottom};screens.push_back(b);if(mi.dwFlags&MONITORINFOF_PRIMARY)primary=b;}return TRUE;
}
void detect(){screens.clear();EnumDisplayMonitors(nullptr,nullptr,monitor,0);}
bool desktopWindow(HWND h){wchar_t c[96]={};GetClassNameW(h,c,96);return !wcscmp(c,L"Progman")||!wcscmp(c,L"WorkerW")||!wcscmp(c,L"Shell_TrayWnd")||!wcscmp(c,L"Shell_SecondaryTrayWnd");}
BOOL CALLBACK subtractWindow(HWND h,LPARAM p){
 if(!IsWindowVisible(h)||IsIconic(h)||h==wall||desktopWindow(h))return TRUE;
 DWORD cloaked=0;if(SUCCEEDED(DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))&&cloaked)return TRUE;
 LONG_PTR ex=GetWindowLongPtrW(h,GWL_EXSTYLE);
 if(ex&WS_EX_TRANSPARENT)return TRUE;
 if(ex&WS_EX_LAYERED){COLORREF key;BYTE alpha;DWORD flags;if(!GetLayeredWindowAttributes(h,&key,&alpha,&flags)||(flags&LWA_COLORKEY)||((flags&LWA_ALPHA)&&alpha<255))return TRUE;}
 RECT r{};if(FAILED(DwmGetWindowAttribute(h,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof(r))))GetWindowRect(h,&r);
 if(r.right<=r.left||r.bottom<=r.top)return TRUE;
 HRGN block=CreateRectRgnIndirect(&r);int t=CombineRgn((HRGN)p,(HRGN)p,block,RGN_DIFF);DeleteObject(block);return t!=NULLREGION;
}
bool covered(){
 HRGN visible=CreateRectRgn(0,0,0,0);
 for(auto b:screens){
  if(!dual&&(b.x!=primary.x||b.y!=primary.y))continue;
  MONITORINFO mi{sizeof(mi)};POINT pt{b.x,b.y};
  if(!GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi)){DeleteObject(visible);return false;}
  RECT r=mi.rcWork;InflateRect(&r,-2,-2);HRGN part=CreateRectRgnIndirect(&r);CombineRgn(visible,visible,part,RGN_OR);DeleteObject(part);
 }
 EnumWindows(subtractWindow,(LPARAM)visible);RECT r;bool yes=GetRgnBox(visible,&r)==NULLREGION;DeleteObject(visible);return yes;
}
struct Callback final:IMFPMediaPlayerCallback{
 atomic<ULONG> refs{1};UINT id; HWND target;
 Callback(UINT g):id(g),target(ui){}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID k,void**out)override{
  if(!out)return E_POINTER;*out=nullptr;
  if(k==IID_IUnknown||k==__uuidof(IMFPMediaPlayerCallback)){*out=static_cast<IMFPMediaPlayerCallback*>(this);AddRef();return S_OK;}return E_NOINTERFACE;
 }
 ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
 ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
 void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER* e)override{
  if(FAILED(e->hrEvent)||e->eEventType==MFP_EVENT_TYPE_ERROR)PostMessageW(target,FAILED_MEDIA,id,e->hrEvent);
  else if(e->eEventType==MFP_EVENT_TYPE_MEDIAITEM_CREATED){
   auto item=reinterpret_cast<MFP_MEDIAITEM_CREATED_EVENT*>(e)->pMediaItem;
   HRESULT hr=item?e->pMediaPlayer->SetMediaItem(item):E_FAIL;
   if(FAILED(hr))PostMessageW(target,FAILED_MEDIA,id,hr);
  }else PostMessageW(target,MEDIA,id,e->eEventType);
 }
};
// On a fresh Explorer session DefView may retain a cached wallpaper behind the icons.
// Request a single repaint of that list after the video child becomes visible.
void refreshIcons(){
 if(!host||!IsWindow(host))return;
 HWND view=FindWindowExW(host,nullptr,L"SHELLDLL_DefView",nullptr);
 if(!view)return;
 HWND list=FindWindowExW(view,nullptr,L"SysListView32",nullptr);
 if(wall&&IsWindow(wall)&&IsWindowVisible(wall)&&(GetWindowLongPtrW(wall,GWL_EXSTYLE)&WS_EX_LAYERED)){
   SetWindowPos(wall,view,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
 }
 if(list)RedrawWindow(list,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
bool retried=false;
struct Pending {wstring path;int quality,layout;bool retry,paused;ULONGLONG due;};
Pending queued{};
void stop(){
 KillTimer(ui,6);KillTimer(ui,7);KillTimer(ui,5);queued={};
 ++gen;ready=playing=wasPaused=false;deadline=0;
 if(player){auto p=player;player=nullptr;p->Shutdown();p->Release();}
 if(wall&&IsWindow(wall)){DestroyWindow(wall);refreshIcons();}wall=host=nullptr;
 activeIndex=-1;current.clear();manual=false;
 info(L"Beendet   ·   Dein bisheriger Hintergrund ist sichtbar");
}
BOOL CALLBACK findHost(HWND h,LPARAM param){
 if(FindWindowExW(h,nullptr,L"SHELLDLL_DefView",nullptr)){
  HWND next=FindWindowExW(nullptr,h,L"WorkerW",nullptr);
  if(next){*(HWND*)param=next;return FALSE;}
 }return TRUE;
}
LRESULT CALLBACK surface(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCHITTEST)return HTTRANSPARENT;
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);if(player&&h==wall)player->UpdateVideo();EndPaint(h,&ps);return 0;}
 return DefWindowProcW(h,m,w,l);
}
bool attach(){
 HWND prog=FindWindowW(L"Progman",nullptr);if(!prog)return false;
 if(!FindWindowExW(prog,nullptr,L"WorkerW",nullptr)){
 DWORD_PTR ignored=0;SendMessageTimeoutW(prog,0x052c,0xD,0,SMTO_ABORTIFHUNG,1500,&ignored);
 SendMessageTimeoutW(prog,0x052c,0xD,1,SMTO_ABORTIFHUNG,1500,&ignored);}
 HWND icons=FindWindowExW(prog,nullptr,L"SHELLDLL_DefView",nullptr);
 bool raised=icons&&(GetWindowLongPtrW(prog,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP);
 if(raised)host=prog;else EnumWindows(findHost,(LPARAM)&host);
 if(!host||!IsWindowVisible(host))return false;
 RECT r{area.x,area.y,area.r,area.b};MapWindowPoints(HWND_DESKTOP,host,(POINT*)&r,2);
 RECT client;GetClientRect(host,&client);if(r.left<-2||r.top<-2||r.right>client.right+2||r.bottom>client.bottom+2)return false;
 wall=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|(raised?WS_EX_LAYERED:0),L"LW.Video",L"",WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,r.left,r.top,r.right-r.left,r.bottom-r.top,host,nullptr,instance,nullptr);
 if(!wall)return false;
 if(raised&&!SetLayeredWindowAttributes(wall,0,255,LWA_ALPHA))return false;
 return SetWindowPos(wall,raised?icons:HWND_TOP,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
}
void tick(){
 if(!player)return;
 if(!IsWindow(wall)||!IsWindow(host)){stop();info(L"Desktop wurde neu geladen. Bitte erneut starten.");show();return;}
 if(!ready){if(deadline&&GetTickCount64()>deadline)PostMessageW(ui,FAILED_MEDIA,gen,E_FAIL);return;}
 SYSTEM_POWER_STATUS p{};bool battery=batteryPause&&GetSystemPowerStatus(&p)&&p.ACLineStatus==0;
 bool hidden=!manual&&!battery&&!locked&&!dark&&covered();
 bool pause=lw::pause(manual,battery,locked,dark,hidden);
 MFP_MEDIAPLAYER_STATE s;if(FAILED(player->GetState(&s)))return;
 if(pause&&s==MFP_MEDIAPLAYER_STATE_PLAYING){if(FAILED(player->Pause()))PostMessageW(ui,FAILED_MEDIA,gen,E_FAIL);}
 if(!pause&&(s==MFP_MEDIAPLAYER_STATE_STOPPED||s==MFP_MEDIAPLAYER_STATE_PAUSED)){if(FAILED(player->Play()))PostMessageW(ui,FAILED_MEDIA,gen,E_FAIL);}
 wstring state=pause?(manual?L"Pause":battery?L"Akkupause":hidden?L"Verdeckt":L"Ruhezustand"):(s==MFP_MEDIAPLAYER_STATE_PLAYING?L"Aktiv":L"Startet");
 wstring line=state+L"   ·   "+current;if(status!=line)info(line);wasPaused=pause;
}
void start(int idx,int q,int mode,bool retry=false){
 detect();if(idx<0||idx>=(int)scenes.size()||screens.empty())return;
 
 bool pan=mode!=1&&lw::panorama(screens);
 if(mode==2&&!pan){info(L"Dual braucht zwei gleich große Bildschirme nebeneinander.");show();return;}
 wstring path=scenes[idx].path+lw::file(q,pan);
 if(!exists(path)){info(L"Videodatei fehlt. Bitte das vollständige Paket entpacken.");show();return;}
 if(!createPlayer){info(L"Windows-Medienfunktionen fehlen. Siehe Anleitung.");show();return;}
 stop();retried=retry;dual=pan;area=primary;
 if(dual){area.x=min(screens[0].x,screens[1].x);area.r=max(screens[0].r,screens[1].r);}
 if(!attach()){stop();info(L"Windows-Desktop nicht erreichbar. Es wurde kein Hintergrund ersetzt.");show();return;}
 activeIndex=idx;activeQuality=q;activeLayout=mode;
 current=scenes[idx].name+L"   /   "+(q==0?L"Laptop":q==1?L"ECO":L"HQ")+(pan?L"   /   Dual":L"   /   Single");
 info(L"Lädt   ·   "+current);deadline=GetTickCount64()+35000;
 auto cb=new Callback(gen);HRESULT hr=createPlayer(nullptr,FALSE,MFP_OPTION_NONE,cb,wall,&player);cb->Release();
 if(SUCCEEDED(hr))hr=player->CreateMediaItemFromURL(path.c_str(),FALSE,0,nullptr);
 if(FAILED(hr))PostMessageW(ui,FAILED_MEDIA,gen,hr);
}
const int W=970,H=610;
float scale=1;
int hover=-1;
struct Btn{int id,x,y,w,h;};
vector<Btn> buttons;
void render(HWND h){
 PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT rc;GetClientRect(h,&rc);
 HDC mem=CreateCompatibleDC(dc);auto bm=CreateCompatibleBitmap(dc,rc.right,rc.bottom);auto old=SelectObject(mem,bm);
 {
 Graphics g(mem);g.Clear(Color(0xff10151c));g.ScaleTransform(scale,scale);g.SetSmoothingMode(SmoothingModeAntiAlias);
 g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 const DWORD white=0xfff0f5f8,muted=0xffadbbc9,mint=0xff91e4cd,card=0xff1e2834,ink=0xff102120;
 FontFamily segoe(L"Segoe UI");auto fam=segoe.IsAvailable()?&segoe:FontFamily::GenericSansSerif();
 auto label=[&](wstring s,int x,int y,int w,int ht,int sz,DWORD c,bool bold=false,bool center=false){
  Font font(fam,(REAL)sz,bold?FontStyleBold:FontStyleRegular,UnitPixel);SolidBrush b(c);StringFormat fmt;
  fmt.SetFormatFlags(StringFormatFlagsNoWrap);fmt.SetTrimming(StringTrimmingEllipsisCharacter);
  fmt.SetLineAlignment(StringAlignmentCenter);if(center)fmt.SetAlignment(StringAlignmentCenter);
  g.DrawString(s.c_str(),-1,&font,RectF((REAL)x,(REAL)y,(REAL)w,(REAL)ht),&fmt,&b);
 };
 auto box=[&](int x,int y,int w,int ht,DWORD color,int r=8){
  GraphicsPath p;int d=2*r;p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);p.AddArc(x+w-d,y+ht-d,d,d,0,90);p.AddArc(x,y+ht-d,d,d,90,90);p.CloseFigure();SolidBrush b(color);g.FillPath(&b,&p);
 };
 buttons.clear();
 auto btn=[&](int id,int x,int y,int w,int ht,wstring text,bool on=false){
  buttons.push_back({id,x,y,w,ht});box(x,y,w,ht,on?mint:hover==id?0xff374656:card);
  label(text,x,y,w,ht,14,on?ink:white,true,true);
 };
 label(L"Living Worlds",24,12,250,48,30,white,true);
 btn(49,286,19,232,38,L"+  Motiv importieren");
 label(to_wstring(screens.size())+(screens.size()==1?L" Monitor":L" Monitore")+L"   /   "+(lw::panorama(screens)?L"Panorama verfügbar":L"Hauptmonitor"),558,21,305,32,14,muted,false,true);
 if(scenes.size()>10){btn(80,866,20,36,32,L"<");btn(81,910,20,36,32,L">");}
 for(int i=first;i<first+10&&i<(int)scenes.size();i++){
  int x=24+(i-first)%5*186,y=76+(i-first)/5*151;bool on=i==selected;
  buttons.push_back({100+i,x,y,177,139});
  box(x,y,177,139,on?mint:hover==100+i?0xff394b5e:card);
  auto im=scenes[i].cover.get();if(im&&im->GetLastStatus()==Ok)g.DrawImage(im,x+3,y+3,171,96);
  label(scenes[i].name,x+8,y+99,161,39,14,on?ink:white,true,true);
 }
 if(scenes.empty())label(L"Öffne eine .lworld-Datei über „Motiv importieren“.",24,150,920,80,20,white);
 label(L"Qualität",24,378,380,30,15,muted,true);
 label(L"Bildschirme",493,378,380,30,15,muted,true);
 for(int i=0;i<3;i++){
  btn(10+i,24+i*149,414,142,40,i==0?L"Laptop":i==1?L"ECO":L"HQ",i==quality);
  btn(20+i,493+i*153,414,146,40,i==0?L"Automatisch":i==1?L"Hauptmonitor":L"Dual",i==layout);
 }
 label(quality==0?L"15 FPS   /   geringste Auflösung":quality==1?L"20 FPS   /   für den Alltag":L"Höchste Auflösung",24,457,450,30,14,muted);
 btn(30,493,463,452,34,batteryPause?L"Akkupause eingeschaltet":L"Akkupause ausgeschaltet");
 SolidBrush rule(Color(0xff30404d));g.FillRectangle(&rule,24,511,921,1);
 label(status,24,520,920,27,15,mint,true);
 btn(40,24,553,225,40,L"Als Hintergrund starten",true);
 btn(41,259,553,166,40,manual?L"Fortsetzen":L"Pause");
 btn(42,435,553,200,40,L"Zurücksetzen");
 btn(43,645,553,300,40,L"Im Hintergrund weiterlaufen");
 }
 BitBlt(dc,0,0,rc.right,rc.bottom,mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(bm);DeleteDC(mem);EndPaint(h,&ps);
}
int hit(LPARAM l){int x=int(GET_X_LPARAM(l)/scale),y=int(GET_Y_LPARAM(l)/scale);for(auto b:buttons)if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)return b.id;return -1;}

void receive(wstring path){
 if(path.empty())return;
 try{
  if(path.size()>32000||path.rfind(L"\\\\",0)==0||_wcsicmp(std::filesystem::path(path).extension().c_str(),L".lworld"))throw 1;
  auto dst=lw::install(path,std::filesystem::path(base)/L"Motive");
  auto was=current;wstring active=activeIndex>=0?scenes[activeIndex].path:L"";
  if(active==demo)stop();
  scan();selected=0;
  for(int j=0;j<(int)scenes.size();++j){
   if(scenes[j].path==dst.wstring()+L"\\")selected=j;
   if(activeIndex>=0&&scenes[j].path==active)activeIndex=j;
  }
  first=(selected/10)*10;layout=0;
  info(L"Importiert: "+scenes[selected].name+L"   /   Zum Anwenden starten");
 }catch(int n){
  info(n==2?L"Teil fehlt. Alle Windows-ZIPs in denselben Ordner entpacken.":n==3?L"Zielordner prüfen. Vorhandene Dateien bleiben erhalten.":L"Motiv beschädigt oder unbekannte Ausgabe.");
 }catch(...){info(L"Import fehlgeschlagen. Speicherplatz und alle Teile prüfen.");}
 show();
}
void browsePack(){
 wchar_t f[32768]={};OPENFILENAMEW x{};x.lStructSize=sizeof(x);x.hwndOwner=ui;
 x.lpstrFile=f;x.nMaxFile=32768;x.lpstrFilter=L"Living Worlds (*.lworld)\0*.lworld\0\0";
 x.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
 if(GetOpenFileNameW(&x))receive(f);
}
// Coalesce successive start requests. Resolve by path in case an import reorders the list.
void schedule(int idx,int q,int mode,bool retry=false){
 if(idx<0||idx>=int(scenes.size()))return;
 if(mode==2){detect();if(!lw::panorama(screens)){info(L"Dual braucht zwei gleich große Bildschirme nebeneinander.");show();return;}}
 Pending request{scenes[idx].path,q,mode,retry,retry&&manual,GetTickCount64()+(retry?1000:240)};
 stop();queued=request;
 info((retry?L"Erneuter HQ-Start   ·   ":L"Wechsel   ·   ")+scenes[idx].name);
 if(!SetTimer(ui,5,retry?1000:240,nullptr)){queued={};start(idx,q,mode,retry);manual=request.paused&&player;}
}
void click(int id){
 if(id>=100)selected=id-100;
 else if(id>=10&&id<=12)quality=id-10;
 else if(id>=20&&id<=22)layout=id-20;
 else switch(id){
 case 49:browsePack();break;
 case 30:batteryPause=!batteryPause;tick();break;
 case 40:schedule(selected,quality,layout);break;
 case 41:if(player){manual=!manual;tick();}else info(L"Bitte zuerst ein Motiv starten.");break;
 case 42:stop();break;
 case 43:if(tray)ShowWindow(ui,SW_HIDE);else ShowWindow(ui,SW_MINIMIZE);break;
 case 44:show();break;
 case 45:SendMessageW(ui,WM_CLOSE,0,0);return;
 case 80:if(first>=10)first-=10;break;
 case 81:if(first+10<(int)scenes.size())first+=10;break;
 }paint();
}
void addTray(){ni.cbSize=sizeof(ni);ni.hWnd=ui;ni.uID=1;ni.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;ni.uCallbackMessage=TRAY;ni.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));lstrcpyW(ni.szTip,L"Living Worlds");tray=Shell_NotifyIconW(NIM_ADD,&ni);}
void popup(){
 POINT p;GetCursorPos(&p);HMENU menu=CreatePopupMenu();
 AppendMenuW(menu,MF_STRING,44,L"Living Worlds öffnen");AppendMenuW(menu,MF_STRING,41,manual?L"Fortsetzen":L"Pause");
 AppendMenuW(menu,MF_STRING,42,L"Hintergrund zurücksetzen");AppendMenuW(menu,MF_STRING,45,L"Beenden");
 SetForegroundWindow(ui);auto id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,ui,nullptr);DestroyMenu(menu);if(id)click(id);
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(taskCreated&&m==taskCreated){addTray();if(!tray)show();SetTimer(h,2,2000,nullptr);return 0;}
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_COPYDATA:{
  auto d=(COPYDATASTRUCT*)l;
  if(!d||d->dwData!=901||!d->lpData||d->cbData<4||d->cbData>64002||d->cbData%2)return FALSE;
  wstring v((wchar_t*)d->lpData,d->cbData/2);
  if(v.back()!=0||v.find(L'\0')!=v.size()-1)return FALSE;v.pop_back();receive(v);return TRUE;
 }
 case WM_SIZE:if(w!=SIZE_MINIMIZED)paint();return 0;
 case WM_PAINT:render(h);return 0;
 case WM_MOUSEMOVE:{int i=hit(l);if(i!=hover){hover=i;paint();}if(i>=0)SetCursor(LoadCursorW(nullptr,IDC_HAND));return 0;}
 case WM_LBUTTONUP:click(hit(l));return 0;
 case WM_KEYDOWN:
  if(w==VK_RETURN)click(40);else if(w==VK_SPACE)click(41);else if(w==VK_ESCAPE)click(42);
  else if(w>=VK_LEFT&&w<=VK_DOWN&&!scenes.empty()){selected=clamp(selected+(w==VK_LEFT?-1:w==VK_RIGHT?1:w==VK_UP?-5:5),0,(int)scenes.size()-1);first=selected/10*10;paint();}return 0;
 case TRAY:if(l==WM_LBUTTONUP)show();else if(l==WM_RBUTTONUP)popup();return 0;
 case WM_TIMER:
  if(w==6||w==7){KillTimer(h,w);if(player&&wall&&ready){refreshIcons();player->UpdateVideo();}return 0;}
  if(w==5){
    if(queued.path.empty()||GetTickCount64()<queued.due)return 0;
    KillTimer(ui,5);auto p=queued;queued={};
    for(int i=0;i<int(scenes.size());i++)if(scenes[i].path==p.path){
     start(i,p.quality,p.layout,p.retry);manual=p.paused&&player;return 0;
    }
    info(L"Bitte Motiv erneut auswählen.");return 0;
  }
  if(w==2){KillTimer(h,2);detect();if(activeIndex>=0){
    int i=activeIndex,q=activeQuality,a=activeLayout;bool paused=manual;
    stop();start(i,q,a);manual=paused&&player;
   }paint();}
  else tick();return 0;
 case WM_DISPLAYCHANGE:SetTimer(h,2,1300,nullptr);return 0;
 case WM_WTSSESSION_CHANGE:if(w==WTS_SESSION_LOCK||w==WTS_SESSION_UNLOCK){locked=w==WTS_SESSION_LOCK;tick();}return 0;
 case WM_POWERBROADCAST:
  if(w==PBT_POWERSETTINGCHANGE){auto p=(POWERBROADCAST_SETTING*)l;if(p&&p->PowerSetting==GUID_CONSOLE_DISPLAY_STATE&&p->DataLength>=4)dark=p->Data[0]==0;}
  if(w==PBT_APMRESUMEAUTOMATIC)dark=false;
  tick();return TRUE;
 case MEDIA:
  if(w!=gen||!player)return 0;
  if(l==MFP_EVENT_TYPE_MEDIAITEM_SET){ready=true;player->SetMute(TRUE);ShowWindow(wall,SW_SHOWNOACTIVATE);player->UpdateVideo();refreshIcons();SetTimer(ui,6,400,nullptr);SetTimer(ui,7,1600,nullptr);tick();}
  if(l==MFP_EVENT_TYPE_PLAYBACK_ENDED){ready=false;deadline=GetTickCount64()+18000;PROPVARIANT pos{};pos.vt=VT_I8;pos.hVal.QuadPart=0;if(FAILED(player->SetPosition(GUID_NULL,&pos)))PostMessageW(ui,FAILED_MEDIA,gen,E_FAIL);else tick();}
  if(l==MFP_EVENT_TYPE_POSITION_SET){ready=true;tick();}
  return 0;
 case FAILED_MEDIA:
  if(w==gen){
   if(activeQuality==2&&activeIndex>=0&&!retried){schedule(activeIndex,2,activeLayout,true);}
   else {wchar_t msg[128];swprintf(msg,128,L"Wiedergabe fehlgeschlagen (0x%08X). Profil wählen und erneut starten.",(unsigned)l);stop();info(msg);show();}
  }return 0;
 case WM_CLOSE:stop();Shell_NotifyIconW(NIM_DELETE,&ni);WTSUnRegisterSessionNotification(h);DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 int ac=0;LPWSTR* av=CommandLineToArgvW(GetCommandLineW(),&ac);
 wstring incoming=av&&ac>=2?av[ac-1]:L"";if(av)LocalFree(av);
 instance=hi;HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\LivingWorldsPlayer120");
 if(GetLastError()==ERROR_ALREADY_EXISTS){HWND other=FindWindowW(CLASS,nullptr);for(int t=0;!other&&t<40;t++){Sleep(50);other=FindWindowW(CLASS,nullptr);}
 if(other){if(!incoming.empty()){COPYDATASTRUCT cd{901,(DWORD)((incoming.size()+1)*sizeof(wchar_t)),(void*)incoming.c_str()};DWORD_PTR ret=0;SendMessageTimeoutW(other,WM_COPYDATA,0,(LPARAM)&cd,SMTO_ABORTIFHUNG,15000,&ret);}
 ShowWindow(other,SW_RESTORE);ShowWindow(other,SW_SHOW);SetForegroundWindow(other);}return 0;}
 wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);base=path;base.resize(base.rfind(L'\\')+1);
 if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
 GdiplusStartupInput input;ULONG_PTR token;if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 2;
 HMODULE mf=LoadLibraryExW(L"mfplay.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(mf)createPlayer=reinterpret_cast<CreateFn>(GetProcAddress(mf,"MFPCreateMediaPlayer"));
 demo=base+L"Demo\\";
 PWSTR data=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_CREATE,nullptr,&data)))return 4;
 base=wstring(data)+L"\\LivingWorlds\\Collection02\\";CoTaskMemFree(data);
 scan();detect();taskCreated=RegisterWindowMessageW(L"TaskbarCreated");
 WNDCLASSW c{};c.lpfnWndProc=surface;c.hInstance=hi;c.lpszClassName=L"LW.Video";RegisterClassW(&c);
 c.lpfnWndProc=proc;c.lpszClassName=CLASS;c.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(1));c.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&c);
 RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 scale=min({1.35f,GetDpiForSystem()/96.f,(work.right-work.left-20)/float(W),(work.bottom-work.top-55)/float(H)});
 DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
 RECT frame{0,0,LONG(W*scale),LONG(H*scale)};AdjustWindowRect(&frame,style,FALSE);
 int width=frame.right-frame.left,height=frame.bottom-frame.top;
 ui=CreateWindowExW(0,CLASS,L"Living Worlds   /   1.3.0   /   Kollektionen 02 + 03",style,(work.left+work.right-width)/2,(work.top+work.bottom-height)/2,width,height,nullptr,nullptr,hi,nullptr);
 if(!ui)return 3;
 addTray();WTSRegisterSessionNotification(ui,NOTIFY_FOR_THIS_SESSION);
 auto power=RegisterPowerSettingNotification(ui,&GUID_CONSOLE_DISPLAY_STATE,DEVICE_NOTIFY_WINDOW_HANDLE);
 SetTimer(ui,1,800,nullptr);ShowWindow(ui,SW_SHOW);UpdateWindow(ui);
 if(!incoming.empty())receive(incoming);else if(scenes.size()==1&&scenes[0].path==demo)info(L"Aurora   /   Drei Profile und Panorama   /   Eigene .lworld-Datei importieren");
 MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 if(power)UnregisterPowerSettingNotification(power);
 scenes.clear();GdiplusShutdown(token);CoUninitialize();CloseHandle(mutex);return 0;
}
