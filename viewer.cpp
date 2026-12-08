#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include "motion.hpp"
#include "gamepad.hpp"
#include "layers.hpp"
#include "encounter.hpp"
#include "audio.hpp"
#include "disc.hpp"
#include "front.hpp"

namespace {
constexpr int frameRates[]={20,30,60,90,120,144,240};
constexpr int widths[]={320,1280,1920,2560,2048,3840,5120,7680};
constexpr int heights[]={240,720,1080,1440,1080,2160,2880,4320};
constexpr double aspects[]={4./3,16./9,16./10,21./9,32./9};
int fps=60,mode=0,res=1,aspect=0;
lomax::Map terrain,trees,towers;
Gamepad pad;
Audio audio;
Layers layers;
bool resetClock=false,confirming=false;
bool helpVisible=false,paused=false;
bool key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
lomax::Hero hero;
lomax::Art art,spinArt,hench,gate,decoration;
unsigned spinTicks=0,recovery=0;
std::map<unsigned,lomax::Art> visuals;
lomax::Art jumpingEnemy,missile,walkArt,duckArt,rollArt,climbArt;
lomax::HelmetFlight shot;
int rope=-1;unsigned grabDelay=0;bool rolling=false;
bool armored=true,ducking=false,walking=false;
unsigned spare=0,selected=0,charges[2]={},hover=0;
bool shotQueued=false,useQueued=false,selectQueued=false,reserveQueued=false;
void clearInput(){shotQueued=useQueued=selectQueued=reserveQueued=false;}
const wchar_t* abilityName(){return selected?L"Flotar":L"Puente";}
lomax::Bytes medieval;
unsigned stage=0,sceneTick=0;
std::vector<lomax::Spawn> objects;
void loadStage(unsigned number){
    auto next=lomax::decodeLayer(medieval,number);
    lomax::buildRock(next);
    auto entries=lomax::placements(medieval,number);
    auto start=std::find_if(entries.begin(),entries.end(),[](auto& obj){return obj.type==16;});
    if(start==entries.end())throw std::runtime_error("Punto inicial ausente.");
    lomax::Hero player;player.spawnX=start->x;player.spawnY=start->y;player.reset(next);
    hero=player;terrain=std::move(next);objects=std::move(entries);stage=number;sceneTick=0;spinTicks=0;
    layers.discard();shot={};hover=recovery=0;walking=ducking=rolling=false;rope=-1;grabDelay=0;clearInput();
}
const lomax::Art* objectArt(const lomax::Spawn& o){
    if(o.type==3)return lomax::lift(o,sceneTick)>0?&jumpingEnemy:&hench;
    if(o.type==35||o.type==33)return &gate;
    auto it=visuals.find(o.type);
    return it==visuals.end()?nullptr:&it->second;
}
void damage(double from){
    if(recovery)return;
    audio.playEffect(5);
    hero.springRise=false;
    if(armored && !shot.active){
        armored=false;hero.vx=hero.x<from?-3:3;hero.vy=-3;hero.grounded=false;hero.boost=0;
    }else{hero.reset(terrain);armored=true;shot={};}
    rope=-1;grabDelay=12;hover=spinTicks=0;recovery=65;
}
void simulate(int move,int vertical,bool jump,bool held,bool running,bool abilityHeld=false){
    using namespace lomax;
    ++sceneTick;
    if(recovery)--recovery;
    if(selectQueued){if(charges[1-selected])selected=1-selected;audio.playEffect(9);}
    if(reserveQueued && !armored && spare){--spare;armored=true;audio.playEffect(8);}
    if(shotQueued && armored && !shot.active){shot.launch(hero);audio.playEffect(2);}
    if(useQueued && charges[selected]){
        --charges[selected];
        if(selected){hover=70;if(!hero.grounded)hero.vy=std::min(hero.vy,-3.);}
        else objects.push_back({Bridge,int(hero.x)+(hero.left?-24:24),int(hero.y)-2});
        audio.playEffect(11);
    }
    clearInput();
    ducking=vertical>0 && hero.grounded && !move && !jump;
    walking=move && !running && !ducking;
    rolling=false;
    if(hero.grounded && running && vertical>0 && move && std::abs(hero.vx)>=2){
        int x=std::clamp(int(hero.x),0,terrain.width-1);
        for(int row=std::max(0,int(hero.y)/16-1);row<=std::min(terrain.height/16-1,int(hero.y)/16);++row){
            auto code=terrain.surfaces[row*(terrain.width/16)+x/16];
            if((code&0xf0)==0xf0 && (code&8?move<0:move>0) && std::abs(row*16+profile(code,x)-hero.y)<=2)rolling=true;
        }
    }
    if(grabDelay)--grabDelay;
    if(rope<0 && !grabDelay && vertical<0){
        for(size_t i=0;i<objects.size();++i){
            const auto& o=objects[i];
            if(o.type==24 && std::abs(hero.x-o.x)<17 && hero.y>=o.y && hero.y-32<=o.y+32*o.parameter){
                rope=int(i);hero.x=o.x;hero.boost=hero.vx=hero.vy=0;hero.grounded=false;break;
            }
        }
    }
    bool dismount=rope>=0 && jump;
    if(dismount){rope=-1;grabDelay=14;hero.grounded=true;hero.vx=move*3.;}
    if(jump && !hero.grounded && !spinTicks){spinTicks=24;audio.playEffect(1);}
    else if(jump && hero.grounded)audio.playEffect(0);
    const double previousY=hero.y;
    if(hover){if(abilityHeld && !hero.grounded)hero.vy=std::min(hero.vy,.3);--hover;}
    const bool fallingOut=hero.y>terrain.height+57;
    if(rope>=0){
        const auto& o=objects[size_t(rope)];
        hero.y=std::clamp(hero.y+vertical*2.5,double(o.y),double(o.y+32*o.parameter+20));
        ++hero.ticks;hero.pose=2;
        if(vertical<0 && hero.y<=o.y){
            double lip=landing(terrain,hero.x,o.y-80,o.y);
            if(std::isfinite(lip)){hero.y=lip;hero.grounded=true;rope=-1;grabDelay=16;}
        }
    }else hero.step(terrain,ducking?0:move,jump,held,running);
    if(fallingOut && hero.grounded && hero.y<previousY-32){shot={};armored=true;rope=-1;grabDelay=12;hover=spinTicks=0;recovery=65;}
    if(shot.step(hero))audio.playEffect(3);
    if(shot.active && solid(terrain,int(shot.x),int(shot.y)))shot.returning=true;
    bool advance=false;
    const Bounds body=ducking?duckArt.bounds:(spinTicks?spinArt.bounds:
        (hero.grounded?(move?(running?Bounds{-17,-35,16,-4}:walkArt.bounds):Bounds{}):Bounds{-11,-31,11,-4}));
    for(auto& o:objects){
        if(o.type==Freed||o.type==Broken){if(++o.timer>=30)o.type=Removed;continue;}
        auto* a=objectArt(o);if(!a)continue;
        double y=o.y-lift(o,sceneTick);
        bool touch=body.hits(hero.x,hero.y,a->bounds,o.x,y);
        bool hit=shot.active && missile.bounds.hits(shot.x,shot.y,a->bounds,o.x,y);
        if(enemy(o.type)||o.type==Pot){
            if(hit || (touch && (spinTicks||rolling))){
                if(hit)shot.returning=true;
                if(o.type==Pot){o.type=Pickup;audio.playEffect(7);}
                else{o.type=Freed;o.y=int(y);audio.playEffect(6);}
                o.timer=0;
            }else if(touch && enemy(o.type))damage(o.x);
        }else if(o.type==Pickup && touch){
            if(o.parameter==0){if(armored)++spare;else armored=true;}
            else{unsigned kind=o.parameter==-5?1:0;++charges[kind];if(!charges[selected])selected=kind;}
            o.type=Removed;audio.playEffect(8);
        }else if(o.type==Checkpoint && touch){
            int floor=int(y)-24;
            if(std::isfinite(landing(terrain,o.x,floor,terrain.height))){
                hero.spawnX=o.x;hero.spawnY=floor;o.type=ActiveCheckpoint;audio.playEffect(8);
            }
        }else if((o.type==Exit||o.type==Finish) && std::abs(hero.x-o.x)<22 && std::abs(hero.y-y)<55)advance=stage<10;
        else if(hazard(o.type) && touch)damage(o.x);
        else if(o.type==Spring && touch && hero.vy>=0){
            hero.springRise=true;hero.grounded=false;hero.vy=-11;hero.boost=0;audio.playEffect(10);
        }else if(platform(o.type) && hero.vy>=0){
            double top=y+a->bounds.top;
            if(hero.x>=o.x+a->bounds.left && hero.x<=o.x+a->bounds.right && previousY<=top+1 && hero.y>=top){
                hero.y=top;hero.grounded=true;hero.vy=0;
            }
        }
    }
    if(spinTicks && (--spinTicks==0 || hero.grounded))spinTicks=0;
    if(advance)loadStage(stage+1);
}

bool freeCamera=false,jumpQueued=false;
double cx=0,cy=320;
enum class Screen {Intro,Title,Options,Game};
Screen screen=Screen::Title;
bool showIntro=true,fullscreen=false,mute=false;
int introTick=0,demoTick=0;
std::vector<lomax::Map> cards;
lomax::Art titleLogo,clouds;
WINDOWPLACEMENT previousWindow{sizeof(WINDOWPLACEMENT)};
bool havePlacement=false,exclusive=false;
void setDisplayMode(bool enable){
    if(!enable){
        if(exclusive)ChangeDisplaySettingsW(nullptr,0);
        exclusive=false;return;
    }
    DEVMODEW dm{};dm.dmSize=sizeof(dm);dm.dmPelsWidth=widths[res];dm.dmPelsHeight=heights[res];
    dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT;
    exclusive=ChangeDisplaySettingsW(&dm,CDS_FULLSCREEN)==DISP_CHANGE_SUCCESSFUL;
}
void toggleFullscreen(HWND w){
    HMONITOR mon=MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST);
    MONITORINFO monitor{sizeof(MONITORINFO)};
    if(!GetMonitorInfoW(mon,&monitor))return;
    if(!fullscreen){
        previousWindow.length=sizeof(previousWindow);
        havePlacement=GetWindowPlacement(w,&previousWindow)!=0;
        if(mode==2 && (monitor.dwFlags&MONITORINFOF_PRIMARY)){
            setDisplayMode(true);GetMonitorInfoW(mon,&monitor);
        }
        SetWindowLongPtrW(w,GWL_STYLE,WS_POPUP|WS_VISIBLE);
        auto r=monitor.rcMonitor;
        SetWindowPos(w,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
    }else{
        setDisplayMode(false);GetMonitorInfoW(mon,&monitor);
        SetWindowLongPtrW(w,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
        if(havePlacement)SetWindowPlacement(w,&previousWindow);
        else{
            auto r=monitor.rcWork;int w0=std::min<int>(widths[res],(r.right-r.left)*4/5);
            int h0=std::min<int>(heights[res],(r.bottom-r.top)*4/5);
            SetWindowPos(w,nullptr,r.left+((r.right-r.left)-w0)/2,r.top+((r.bottom-r.top)-h0)/2,w0,h0,SWP_NOZORDER);
        }
        SetWindowPos(w,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    }
    fullscreen=!fullscreen;resetClock=true;
}
void freshGame(){
    loadStage(0);spare=selected=charges[0]=charges[1]=0;armored=true;
    clearInput();jumpQueued=freeCamera=helpVisible=paused=false;cx=0;cy=std::max(0.,hero.y-168);
}
void frontButton(bool start,bool select,bool action){
    if(screen==Screen::Intro){if(start||select){screen=Screen::Title;demoTick=0;}return;}
    if(screen==Screen::Options){
        if(start||select){screen=Screen::Title;return;}
        if(action){mute=!mute;audio.pause(mute);}
        return;
    }
    if(select)screen=Screen::Options;
    else if(start){freshGame();screen=Screen::Game;resetClock=true;}
}
void demoStep(){
    if(++demoTick>=330){freshGame();demoTick=0;}
    bool jump=(demoTick==65||demoTick==160||demoTick==245);
    bool spin=(demoTick==75||demoTick==170);
    shotQueued=demoTick==205;
    simulate(1,0,jump||spin,true,true);
}


void populate(HWND dialog,int id,std::initializer_list<const wchar_t*> choices,int selected) {
    for(auto item:choices) SendDlgItemMessageW(dialog,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(item));
    SendDlgItemMessageW(dialog,id,CB_SETCURSEL,selected,0);
}
INT_PTR CALLBACK settings(HWND dialog,UINT msg,WPARAM wp,LPARAM) {
    if(msg==WM_INITDIALOG) {
        DWORD saved=1,bytes=sizeof(saved);
        RegGetValueW(HKEY_CURRENT_USER,L"Software\\LomaxNative",L"MostrarPresentacion",RRF_RT_REG_DWORD,nullptr,&saved,&bytes);
        CheckDlgButton(dialog,106,saved?BST_CHECKED:BST_UNCHECKED);
        SetTimer(dialog,1,50,nullptr);
        populate(dialog,101,{L"20 FPS",L"30 FPS",L"60 FPS",L"90 FPS",L"120 FPS",L"144 FPS",L"240 FPS"},2);
        populate(dialog,102,{L"Ventana",L"Sin bordes",L"Pantalla completa"},0);
        populate(dialog,103,{L"Base del visor (320 x 240)",L"720p",L"1080p",L"1440p",L"2K DCI (2048 x 1080)",L"4K UHD",L"5K",L"8K UHD"},1);
        populate(dialog,104,{L"4:3",L"16:9",L"16:10",L"21:9",L"32:9"},0);
        return TRUE;
    }
    if(msg==WM_TIMER){
        pad.pump();SetDlgItemTextW(dialog,105,pad.status().c_str());return TRUE;
    }
    if(msg==WM_COMMAND && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        auto selected=[dialog](int id){return int(SendDlgItemMessageW(dialog,id,CB_GETCURSEL,0,0));};
        if(LOWORD(wp)==IDOK){
            showIntro=IsDlgButtonChecked(dialog,106)==BST_CHECKED;DWORD saved=showIntro;
            RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\LomaxNative",L"MostrarPresentacion",REG_DWORD,&saved,sizeof(saved));
        }
        fps=frameRates[selected(101)];mode=selected(102);res=selected(103);aspect=selected(104);
        EndDialog(dialog,LOWORD(wp));return TRUE;
    }
    if(msg==WM_CLOSE){EndDialog(dialog,IDCANCEL);return TRUE;}
    return FALSE;
}
int viewWidth(){return int(std::round(240*aspects[aspect]));}
void draw(HWND window,HDC dc) {
    RECT rect{};GetClientRect(window,&rect);
    int w=rect.right,h=rect.bottom;
    if(w<=0||h<=0)return;
    if(screen==Screen::Intro){
        FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        const auto& card=cards[std::min<size_t>(introTick/120,cards.size()-1)];
        int dw=std::min(w,h*4/3),dh=dw*3/4;
        BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=card.width;
        info.bmiHeader.biHeight=-card.height;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
        StretchDIBits(dc,(w-dw)/2,(h-dh)/2,dw,dh,0,0,card.width,card.height,card.rgb.data(),&info,DIB_RGB_COLORS,SRCCOPY);
        return;
    }
    int canvasW=fullscreen?w:std::min(w,widths[res]), canvasH=fullscreen?h:std::min(h,heights[res]);
    double scale=std::min(double(canvasW)/viewWidth(),double(canvasH)/240);
    int dw=int(viewWidth()*scale),dh=int(240*scale);
    int left=(w-dw)/2,top=(h-dh)/2;
    layers.prepare(window,w,h,terrain,trees,towers);
    auto* rt=layers.target.Get();
    rt->BeginDraw();
    rt->SetTransform(D2D1::Matrix3x2F::Identity());
    rt->Clear(D2D1::ColorF(D2D1::ColorF::Black));
    auto clipRect=D2D1::RectF(float(left),float(top),float(left+dw),float(top+dh));
    rt->PushAxisAlignedClip(clipRect,D2D1_ANTIALIAS_MODE_ALIASED);
    rt->Clear(D2D1::ColorF(0x9bbbe1));
    const auto view=D2D1::Matrix3x2F::Scale(float(scale),float(scale))*D2D1::Matrix3x2F::Translation(float(left),float(top));
    rt->SetTransform(view);
    for(int y=-128;y<368;y+=128)for(int x=-int(cx/12)%160;x<viewWidth();x+=160){
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(x),float(y+128-int(cy/12)%128))*view);
        for(const auto& part:clouds.clips[0][0])layers.sprite(part,clouds);
    }
    rt->SetTransform(view);
    layers.tile(layers.towers.Get(),float(cx/4),float(cy/6),float(viewWidth()));
    layers.tile(layers.trees.Get(),float(cx/2),float(cy/3),float(viewWidth()));
    for(const auto& obj:objects)if(obj.type==7){
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(obj.x-cx),float(obj.y-cy))*view);
        for(const auto& p:decoration.clips[0][0])layers.sprite(p,decoration);
    }
    rt->SetTransform(D2D1::Matrix3x2F::Translation(float(-cx),float(-cy))*view);
    rt->DrawBitmap(layers.ground.Get(),nullptr,1,D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    for(const auto& obj:objects){
        auto* atlas=objectArt(obj);
        if(!atlas || obj.x<cx-160 || obj.x>cx+viewWidth()+160)continue;
        const auto& poses=atlas->clips[0];
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(obj.x-cx),float(obj.y-lomax::lift(obj,sceneTick)-cy))*view);
        if(obj.type==24){
            for(int i=1;i<=obj.parameter;++i){
                rt->SetTransform(D2D1::Matrix3x2F::Translation(float(obj.x-cx),float(obj.y+32*i-cy))*view);
                for(const auto& part:poses[0])layers.sprite(part,*atlas);
            }
            continue;
        }
        unsigned tick=obj.type==lomax::Freed?obj.timer:sceneTick+obj.x;
        for(const auto& p:poses[(tick/6)%poses.size()])layers.sprite(p,*atlas);
    }
    if(shot.active){
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(shot.x-cx),float(shot.y-cy))*view);
        for(const auto& p:missile.clips[0][(sceneTick/2)%missile.clips[0].size()])layers.sprite(p,missile);
    }
    bool special=rope>=0||rolling||spinTicks||ducking||(walking && hero.grounded);
    const auto& actor=rope>=0?climbArt:rolling?rollArt:spinTicks?spinArt:(ducking?duckArt:((walking && hero.grounded)?walkArt:art));
    const auto& clip=actor.clips[special?0:hero.pose];
    size_t frame=hero.pose==2?std::min<size_t>(hero.ticks/4,clip.size()-1):(hero.ticks/(hero.pose?4:6))%clip.size();
    rt->SetTransform(D2D1::Matrix3x2F::Scale(hero.left?-1.f:1.f,1.f)*D2D1::Matrix3x2F::Translation(float(hero.x-cx),float(hero.y-cy))*view);
    if(spinTicks)frame=(24-spinTicks)/3%clip.size();
    if(!recovery || recovery%8<5)for(const auto& part:clip[frame])layers.sprite(part,actor);
    if(screen==Screen::Title){
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(viewWidth()/2),74.f)*view);
        for(const auto& part:titleLogo.clips[0][0])layers.sprite(part,titleLogo);
    }
    rt->PopAxisAlignedClip();
    if(rt->EndDraw()==D2DERR_RECREATE_TARGET){layers.discard();return;}
    SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(0,0,0));SetTextColor(dc,RGB(255,255,255));
    if(screen==Screen::Title || screen==Screen::Options){
        RECT menu{left,top+dh*3/5,left+dw,top+dh};
        const wchar_t* text=screen==Screen::Title?L"Options / Enter   Empezar juego\nCreate / Tab   Opciones":
            (mute?L"OPCIONES\nAudio: desactivado  [Cruz / Espacio]\nCreate / Tab   Volver":L"OPCIONES\nAudio: activado  [Cruz / Espacio]\nCreate / Tab   Volver");
        DrawTextW(dc,text,-1,&menu,DT_CENTER|DT_TOP|DT_NOPREFIX);return;
    }
    std::wstring status=L"Mapa "+std::to_wstring(stage+1)+L"   Casco "+(armored?(shot.active?L"en vuelo":L"equipado"):L"perdido")+L"   Reserva "+std::to_wstring(spare)+L"   "+abilityName()+L" "+std::to_wstring(charges[selected]);
    TextOutW(dc,left+4,top+2,status.c_str(),int(status.size()));
    if(paused||helpVisible){
        RECT box{left+8,top+8,std::min(left+dw,left+570),std::min(top+dh,top+180)};
        FillRect(dc,&box,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        InflateRect(&box,-6,-4);SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
        std::wstring guide=helpVisible?
            L"F1: cerrar ayuda\nMover: WASD o flechas | Cruceta. Arriba: trepar. Shift | R1: correr\nSaltar: K o Espacio | Cruz. Pulsar otra vez en el aire: giro.\nCasco: J | Circulo. Habilidad: L | Cuadrado. Reserva: I | Triangulo.\nElegir habilidad: Tab | Create. Pausa: Enter | Options.\nF11: pantalla completa. F2: camara libre. Esc: confirmar salida.":
            L"PAUSA  |  Enter u Options para continuar";
        guide+=L"\n"+pad.status();
        DrawTextW(dc,guide.c_str(),-1,&box,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
    }
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_PAINT){
        PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);
        try{draw(w,dc);}catch(const std::exception& e){EndPaint(w,&ps);MessageBoxA(w,e.what(),"Error de video",MB_ICONERROR);DestroyWindow(w);return 0;}
        EndPaint(w,&ps);return 0;
    }
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_CLOSE || (msg==WM_KEYDOWN && wp==VK_ESCAPE)){
        if(confirming || (msg==WM_KEYDOWN && (lp&(1LL<<30))))return 0;
        confirming=true;jumpQueued=false;audio.pause(true);
        int choice=MessageBoxW(w,L"¿Quieres salir del juego?",L"Lomax",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2);
        pad.pump();confirming=false;resetClock=true;
        if(choice==IDYES)DestroyWindow(w);else audio.pause(mute||helpVisible||paused);
        return 0;
    }
    if(msg==WM_KEYDOWN && !(lp&(1LL<<30))){
        if(wp==VK_F11){toggleFullscreen(w);return 0;}
        if(screen!=Screen::Game){frontButton(wp==VK_RETURN,wp==VK_TAB,wp==VK_SPACE);return 0;}
        if(wp==VK_F1 || wp==VK_RETURN){
            if(wp==VK_F1)helpVisible=!helpVisible;else paused=!paused;
            audio.pause(mute||helpVisible||paused);jumpQueued=false;clearInput();resetClock=true;
        }else if(!helpVisible && !paused){
            if(wp==VK_F2){freeCamera=!freeCamera;clearInput();jumpQueued=false;}
            if(!freeCamera){
                if(wp==VK_SPACE || wp=='K')jumpQueued=true;
                if(wp=='J')shotQueued=true;
                if(wp=='L')useQueued=true;
                if(wp==VK_TAB)selectQueued=true;
                if(wp=='I')reserveQueued=true;
            }
        }
    }
    if(msg==WM_KILLFOCUS)jumpQueued=false;
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
int launch(HINSTANCE app) {
    pad.start();
    if(DialogBoxParamW(app,MAKEINTRESOURCEW(1),nullptr,settings,0)!=IDOK)return 0;
    auto folder=lomax::chooseDiscFolder();if(folder.empty())return 0;
    auto cd=lomax::openDisc(folder);
    const auto& source=cd.files[0];
    std::ifstream disc(source,std::ios::binary);disc.exceptions(std::ios::failbit|std::ios::badbit);
    if(std::filesystem::file_size(source)!=37514400)throw std::runtime_error("Tamano incorrecto para la pista 01 PAL.");
    disc.seekg(15628LL*2352+24);
    char boot[68];disc.read(boot,sizeof boot);
    if(std::string(boot,sizeof boot).find("sles_004.51;1")==std::string::npos)throw std::runtime_error("Se requiere SLES-00451.");
    auto readWorld=[&disc](int sector,size_t length){
        lomax::Bytes world(length);
        for(size_t i=0;i<length;i+=2048){
            disc.seekg((sector+static_cast<long long>(i/2048))*2352+24);
            disc.read(reinterpret_cast<char*>(&world[i]),std::min<size_t>(2048,length-i));
        }
        return world;
    };
    medieval=readWorld(13742,1310488);
    auto colors=lomax::stageColors(medieval);
    hench=lomax::stageActor(medieval,3,"YATS",colors);
    jumpingEnemy=lomax::stageActor(medieval,3,"PMUJ",colors);
    gate=lomax::stageActor(medieval,35,"TIXE",colors);
    decoration=lomax::stageActor(medieval,7,"ARAP",colors);
    trees=lomax::decodeLayer(medieval,11,&colors);
    towers=lomax::decodeLayer(medieval,12,&colors);

    auto common=readWorld(13183,1003820);
    art=lomax::stageActor(common,0,"1ATS",lomax::stageColors(common));
    art.clips[1]=lomax::stageActor(common,0," NUR",lomax::stageColors(common)).clips[0];
    art.clips[2]=lomax::stageActor(common,0,"1PMJ",lomax::stageColors(common)).clips[0];spinArt=lomax::stageActor(common,0,"NIPS",lomax::stageColors(common));
    auto commonColors=lomax::stageColors(common);
    auto sourceArt=[&](unsigned id,const char* seq){return lomax::stageActor(common,id,seq,commonColors);};
    missile=sourceArt(1,"SNIE");duckArt=sourceArt(0,"KCUD");walkArt=sourceArt(0,"KLAW");
    rollArt=sourceArt(0,"54UR");climbArt=sourceArt(0,"MILC");
    visuals[lomax::Freed]=sourceArt(4,"POLP");visuals[lomax::Pot]=sourceArt(3,"YALC");
    visuals[lomax::Pickup]=sourceArt(2,"MLEH");visuals[lomax::Bridge]=sourceArt(0,"2IUB");
    for(auto entry:std::map<unsigned,std::string>{{24,"EPOR"},{17," DAP"},{34,"SNIE"},{49,"YATS"},{44,"HSIF"},{29," SIV"},{37,"HCUO"},{38,"HCUO"},{39,"HCUO"},{56,"HCUO"},{57,"HCUO"},{58,"HCUO"},{23,"NIAM"},{47,"NIAM"},{48,"NIAM"},{26,"EERT"},{27,"EERT"},{28,"EERT"}})
        visuals[entry.first]=lomax::stageActor(medieval,entry.first,entry.second,colors);
    visuals[lomax::ActiveCheckpoint]=lomax::stageActor(medieval,34,"IEWZ",colors);
    loadStage(0);
    auto title=readWorld(14382,353848);titleLogo=lomax::stageActor(title,13,"OGOL",lomax::stageColors(title));
    clouds=lomax::stageActor(medieval,0,"ARAP",colors);
    if(showIntro){
        cards.push_back(lomax::warningScreen(readWorld(15629,327700)));
        auto logos=readWorld(13119,129800);
        for(unsigned i=0;i<5;++i)cards.push_back(lomax::decodeLayer(logos,i));
        screen=Screen::Intro;
    }
    auto sounds=readWorld(24,294984);
    audio.start(cd.files[1],sounds);
    WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=app;wc.lpszClassName=L"LomaxTerrain";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc))throw std::runtime_error("Error al registrar la ventana.");
    fullscreen=mode!=0;
    if(mode==2)setDisplayMode(true);
    DWORD style=mode==0?WS_OVERLAPPEDWINDOW:WS_POPUP;
    RECT r{0,0,widths[res],heights[res]};
    if(mode==0)AdjustWindowRect(&r,style,FALSE);
    else {r.right=GetSystemMetrics(SM_CXSCREEN);r.bottom=GetSystemMetrics(SM_CYSCREEN);}
    HWND win=CreateWindowW(wc.lpszClassName,L"Lomax - terreno medieval | F1: controles",style,mode?0:CW_USEDEFAULT,mode?0:CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,app,nullptr);
    if(!win)throw std::runtime_error("Error al crear la ventana.");
    ShowWindow(win,SW_SHOW);
    using Clock=std::chrono::steady_clock;
    auto prev=Clock::now(), next=prev;
    double accumulator=0;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return 0;TranslateMessage(&m);DispatchMessageW(&m);}
        auto now=Clock::now();
        if(resetClock){prev=next=now;accumulator=0;resetClock=false;}
        if(now<next){MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD(std::ceil(std::chrono::duration<double,std::milli>(next-now).count())),QS_ALLINPUT);continue;}
        double dt=std::min(0.1,std::chrono::duration<double>(now-prev).count());prev=now;
        next+=std::chrono::nanoseconds(1000000000/fps);if(next<now)next=now;
        if(GetForegroundWindow()==win){
            pad.pump();
            if(screen!=Screen::Game){
                frontButton(pad.pause,pad.select,pad.press);
                if(screen!=Screen::Game){
                    accumulator+=dt;
                    while(accumulator>=1./50){
                        accumulator-=1./50;
                        if(screen==Screen::Intro && ++introTick>=int(cards.size())*120)screen=Screen::Title;
                        if(screen==Screen::Title)demoStep();
                    }
                    cx=std::clamp(hero.x-viewWidth()/2,0.,double(std::max(0,terrain.width-viewWidth())));
                    cy=std::clamp(hero.y-168,0.,double(std::max(0,terrain.height-240)));
                }
                InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);continue;
            }
            if(pad.pause){paused=!paused;audio.pause(mute||paused||helpVisible);jumpQueued=false;clearInput();}
            if(!helpVisible && !paused && !freeCamera){
                jumpQueued|=pad.press;shotQueued|=pad.shoot;useQueued|=pad.action;
                reserveQueued|=pad.reserve;selectQueued|=pad.select;
            }
            int move=std::clamp(int(key(VK_RIGHT)||key('D'))-int(key(VK_LEFT)||key('A'))+pad.axis(),-1,1);
            int vertical=std::clamp(int(key(VK_DOWN)||key('S'))-int(key(VK_UP)||key('W'))+pad.axis(true),-1,1);
            bool held=key(VK_SPACE)||key('K')||pad.button(SDL_CONTROLLER_BUTTON_A);
            if(helpVisible||paused){accumulator=0;InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);continue;}
            if(!freeCamera){
                accumulator+=dt;
                while(accumulator>=1./50){
                    simulate(move,vertical,jumpQueued,held,key(VK_SHIFT)||pad.button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER),key('L')||pad.button(SDL_CONTROLLER_BUTTON_X));
                    jumpQueued=false;accumulator-=1./50;
                }
                cx=std::clamp(hero.x-viewWidth()/2,0.,double(std::max(0,terrain.width-viewWidth())));
                cy=std::clamp(hero.y-168,0.,double(std::max(0,terrain.height-240)));
            }else{
                cx=std::clamp(cx+200*dt*move,0.,double(std::max(0,terrain.width-viewWidth())));
                cy=std::clamp(cy+200*dt*vertical,0.,double(std::max(0,terrain.height-240)));
            }
        }else {pad.pump();accumulator=0;jumpQueued=false;clearInput();}
        if(!IsIconic(win)){InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);}
    }
}
}
int WINAPI WinMain(HINSTANCE app,HINSTANCE,LPSTR,int) {
    SetProcessDPIAware();
    int result=1;
    try{result=launch(app);}catch(const std::exception& e){MessageBoxA(nullptr,e.what(),"Lomax",MB_ICONERROR);}

    setDisplayMode(false);return result;
}
