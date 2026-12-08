#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include "motion.hpp"
#include "gamepad.hpp"
#include "layers.hpp"
#include "gameplay.hpp"
#include "audio.hpp"
#include "disc.hpp"
#include "front.hpp"
#include "boot_art.hpp"
#include "intro_movie.hpp"

namespace {
using namespace lomax_game;
constexpr int frameRates[]={20,30,60,90,120,144,240};
constexpr int widths[]={320,1280,1920,2560,2048,3840,5120,7680};
constexpr int heights[]={240,720,1080,1440,1080,2160,2880,4320};
constexpr double aspects[]={4./3,16./9,16./10,21./9,32./9};
int fps=60,mode=0,res=1,aspect=0;
lomax::Map trees,towers;
Gamepad pad;
Audio audio;
Layers layers;
bool resetClock=false,confirming=false,gameClosed=false;
bool helpVisible=false,paused=false;
bool key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
int jumpQueued=0;
double cx=0,cy=320;
enum class Screen {Intro,Title,Options,Game};
Screen screen=Screen::Title;
bool showIntro=true,fullscreen=false,mute=false;
int introTick=0,demoTick=0;
IntroMovie introMovie;
HWND gameWindow=nullptr;
std::filesystem::path movieDir;
constexpr int cardTicks=120,bootCards=2;
std::vector<lomax::Map> cards;
lomax::Art titleLogo,clouds;
std::vector<std::string> discText;
void loadText(const lomax::Bytes& bytes){
    std::string data(bytes.begin()+1405,bytes.end());
    size_t begin=0;
    while(discText.size()<32){
        size_t end=data.find("\r\n#",begin);
        if(end==std::string::npos)throw std::runtime_error("Texto PAL incompleto.");
        discText.push_back(data.substr(begin,end-begin));
        auto next=data.find("\r\n",end+3);
        if(next==std::string::npos)throw std::runtime_error("Texto PAL truncado.");
        begin=next+2;
    }
}
void caption(const std::string& text,float center,float y,const D2D1::Matrix3x2F& view){
    static const std::string glyphs="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?+-'()/";
    size_t pos=0;
    while(pos<text.size()){
        size_t end=text.find_first_of("\r\n",pos);
        auto line=text.substr(pos,end-pos);float x=center-float(line.size())*4;
        for(char c:line){
            auto index=glyphs.find(c);
            if(index<font.clips[0].size()){
                layers.target->SetTransform(D2D1::Matrix3x2F::Translation(x+4,y)*view);
                for(const auto& piece:font.clips[0][index])layers.sprite(piece,font);
            }
            x+=8;
        }
        if(end==std::string::npos)break;
        pos=text.find_first_not_of("\r\n",end);y+=10;
    }
}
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
        SetWindowLongPtrW(w,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);
        auto r=monitor.rcMonitor;
        SetWindowPos(w,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
    }else{
        setDisplayMode(false);GetMonitorInfoW(mon,&monitor);
        SetWindowLongPtrW(w,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE|WS_CLIPCHILDREN);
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
    clearInput();jumpQueued=0;helpVisible=paused=false;cx=0;cy=std::max(0.,hero.y-168);
}
void introPage(int page){
    introMovie.stop();
    bool playing=page<bootCards && introMovie.open(gameWindow,movieDir/(page?L"playstation.mp4":L"sony.mp4"));
    audio.setIntroCue(playing?bootCards:page);
}
void advanceIntro(bool skip){
    int oldPage=introTick/cardTicks;
    if(introMovie.control && !skip){
        if(!introMovie.finished())return;
        skip=true;
    }
    if(skip)introTick=(introTick/cardTicks+1)*cardTicks;
    else ++introTick;
    if(introTick>=(int(cards.size())+bootCards)*cardTicks){
        screen=Screen::Title;demoTick=0;audio.setIntroCue(-1);audio.pause(mute);
    }else if(oldPage!=introTick/cardTicks)introPage(introTick/cardTicks);
}
void frontButton(bool start,bool select,bool action){
    if(screen==Screen::Intro){if(start||action)advanceIntro(true);return;}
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
#include "launcher.hpp"
#include "boot_draw.hpp"
int viewWidth(){return int(std::round(240*aspects[aspect]));}
void draw(HWND window,HDC dc) {
    RECT rect{};GetClientRect(window,&rect);
    int w=rect.right,h=rect.bottom;
    if(w<=0||h<=0)return;
    if(screen==Screen::Intro){
        if(introMovie.control)return;
        FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        int page=introTick/cardTicks;
        if(page<bootCards){bootScreen(dc,w,h,page==0,introTick%cardTicks);return;}
        const auto& card=cards.at(page-bootCards);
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
        if(obj.type==32){
            const auto& waves=visuals.at(32);const auto& frames=waves.clips[0];
            for(int x=int(cx)/32*32-32;x<cx+viewWidth()+32;x+=32){
                rt->SetTransform(D2D1::Matrix3x2F::Translation(float(x-cx),float(obj.y-cy))*view);
                for(const auto& part:frames[(sceneTick/6+x/32+64)%frames.size()])layers.sprite(part,waves);
            }
            continue;
        }
        auto* atlas=objectArt(obj);
        if(!atlas || obj.x<cx-160 || obj.x>cx+viewWidth()+160)continue;
        const auto& poses=atlas->clips[0];
        rt->SetTransform(D2D1::Matrix3x2F::Scale((obj.type==49||obj.type==15) && obj.dx<0?-1.f:1.f,1.f)*D2D1::Matrix3x2F::Translation(float(obj.x-cx),float(obj.y-lomax::lift(obj,sceneTick)-cy))*view);
        if(obj.type==24){
            int bottom=obj.y+32*obj.parameter;
            // The first pose starts 32 px above its origin. The second is the tip.
            for(int base=bottom;base-32>=obj.climbTop-31;base-=32){
                rt->SetTransform(D2D1::Matrix3x2F::Translation(float(obj.x-cx),float(base-cy))*view);
                for(const auto& part:poses[0])layers.sprite(part,*atlas);
            }
            rt->SetTransform(D2D1::Matrix3x2F::Translation(float(obj.x-cx),float(bottom-cy))*view);
            for(const auto& part:poses.at(1))layers.sprite(part,*atlas);
            continue;
        }
        unsigned tick=(obj.type==lomax::Freed||obj.type==lomax::Blast)?obj.timer:sceneTick+obj.x;
        for(const auto& p:poses[(tick/6)%poses.size()])layers.sprite(p,*atlas);
    }
    if(stage==10 && boss.health>2 && boss.launched){
        const auto& bomb=visuals.at(lomax::AirMissile);
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(boss.x-cx),float(boss.y-cy))*view);
        for(const auto& p:bomb.clips[0][(sceneTick/5)%bomb.clips[0].size()])layers.sprite(p,bomb);
    }
    if(shot.active){
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(shot.x-cx),float(shot.y-cy))*view);
        for(const auto& p:missile.clips[0][(sceneTick/2)%missile.clips[0].size()])layers.sprite(p,missile);
    }
    bool hurt=recovery>49 && !armored;
    bool special=deathTicks||hurt||rope>=0||rolling||spinTicks||ducking||(walking && hero.grounded);
    const auto& actor=deathTicks?deathArt:hurt?hurtArt:rope>=0?climbArt:rolling?rollArt:spinTicks?spinArt:(ducking?duckArt:((walking && hero.grounded)?walkArt:art));
    const auto& clip=actor.clips[special?0:hero.pose];
    size_t frame=hero.pose==2?std::min<size_t>(hero.ticks/4,clip.size()-1):(hero.ticks/(hero.pose?4:6))%clip.size();
    rt->SetTransform(D2D1::Matrix3x2F::Scale(hero.left?-1.f:1.f,1.f)*D2D1::Matrix3x2F::Translation(float(hero.x-cx),float(hero.y-cy))*view);
    if(rope>=0)frame=(int(hero.y)/4)%clip.size();
    if(spinTicks)frame=(24-spinTicks)/3%clip.size();
    if(deathTicks)frame=(32-deathTicks)*clip.size()/32;
    if(deathTicks || hurt || !recovery || recovery%8<5)for(const auto& part:clip[frame])
        if(!part.helmetLayer || (armored && !shot.active))layers.sprite(part,actor);
    if(screen==Screen::Title){
        rt->SetTransform(D2D1::Matrix3x2F::Translation(float(viewWidth()/2),74.f)*view);
        for(const auto& part:titleLogo.clips[0][0])layers.sprite(part,titleLogo);
    }
    if(screen==Screen::Title){
        caption("START   "+discText.at(15),viewWidth()/2.f,170,view);
        caption("SELECT   "+discText.at(14),viewWidth()/2.f,186,view);
    }else if(screen==Screen::Options){
        caption(discText.at(14),viewWidth()/2.f,94,view);
        caption(mute?"AUDIO  OFF":"AUDIO  ON",viewWidth()/2.f,135,view);
        caption("SELECT   VOLVER",viewWidth()/2.f,164,view);
    }else if(screen==Screen::Game){
        for(const auto& o:objects)if(o.type==30 && o.timer>=21 && std::abs(hero.x-o.x)<48 && o.parameter>=0 && o.parameter<14){
            caption(discText[o.parameter],viewWidth()/2.f,30,view);break;
        }
    }
    rt->PopAxisAlignedClip();
    if(rt->EndDraw()==D2DERR_RECREATE_TARGET){layers.discard();return;}
    SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(0,0,0));SetTextColor(dc,RGB(255,255,255));
    if(screen!=Screen::Game)return;
    if(stage==10 && boss.won){
        const wchar_t* msg=L"Mundo medieval completado | Enter / Options: titulo";
        TextOutW(dc,left+4,top+2,msg,lstrlenW(msg));
    }
    if(paused||helpVisible){
        RECT box{left+8,top+8,std::min(left+dw,left+570),std::min(top+dh,top+180)};
        FillRect(dc,&box,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        InflateRect(&box,-6,-4);SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
        std::wstring guide=helpVisible?
            L"F1: cerrar ayuda\nMover: WASD o flechas | Cruceta. Arriba: trepar. Shift | R1: correr\nSaltar: K o Espacio | Cruz. Pulsar otra vez en el aire: giro.\nCasco: J | Circulo. Habilidad: L | Cuadrado. Reserva: I | Triangulo.\nElegir habilidad: Tab | Create. Pausa: Enter | Options.\nF11: pantalla completa. Esc: confirmar salida.":
            L"PAUSA  |  Enter u Options para continuar";
        guide+=L"\n"+pad.status();
        DrawTextW(dc,guide.c_str(),-1,&box,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
    }
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_SIZE)introMovie.resize(w);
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
        if(boss.won && wp==VK_RETURN){freshGame();screen=Screen::Title;return 0;}
        if(wp==VK_F11){toggleFullscreen(w);return 0;}
        if(screen!=Screen::Game){frontButton(wp==VK_RETURN,wp==VK_TAB,wp==VK_SPACE);return 0;}
        if(wp==VK_F1 || wp==VK_RETURN){
            if(wp==VK_F1)helpVisible=!helpVisible;else paused=!paused;
            audio.pause(mute||helpVisible||paused);jumpQueued=false;clearInput();resetClock=true;
        }else if(!helpVisible && !paused){
            {
                if(wp==VK_SPACE || wp=='K')jumpQueued=std::min(2,jumpQueued+1);
                if(wp=='J')shotQueued=true;
                if(wp=='L')useQueued=true;
                if(wp==VK_TAB)selectQueued=true;
                if(wp=='I')reserveQueued=true;
            }
        }
    }
    if(msg==WM_KILLFOCUS)jumpQueued=false;
    if(msg==WM_DESTROY){gameClosed=true;PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
int launch(HINSTANCE app) {
    pad.start();
    int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    bool play=argv && argc==2 && std::wstring(argv[1])==L"--play";if(argv)LocalFree(argv);
    if(!play)return int(DialogBoxParamW(app,MAKEINTRESOURCEW(1),nullptr,settings,0));
    loadOptions();auto folder=discFolder();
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
    loadText(readWorld(15797,8192));
    loadActors(readWorld(13183,1003820));
    auto colors=lomax::stageColors(medieval);
    trees=lomax::decodeLayer(medieval,11,&colors);
    towers=lomax::decodeLayer(medieval,12,&colors);
    loadStage(0);
    auto title=readWorld(14382,353848);titleLogo=lomax::stageActor(title,13,"OGOL",lomax::stageColors(title));
    clouds=lomax::stageActor(medieval,0,"ARAP",colors);
    if(showIntro){
        bootLogo=lomax::bootFaces(readWorld(5,0x3278));
        cards.push_back(lomax::warningScreen(readWorld(15629,327700)));
        auto logos=readWorld(13119,129800);
        for(unsigned i=0;i<5;++i)cards.push_back(lomax::decodeLayer(logos,i));
        screen=Screen::Intro;
    }
    auto sounds=readWorld(24,294984);
    if(showIntro)audio.setIntroCue(0);
    audio.start(cd.files[1],sounds);
    WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=app;wc.lpszClassName=L"LomaxTerrain";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc))throw std::runtime_error("Error al registrar la ventana.");
    fullscreen=mode!=0;
    if(mode==2)setDisplayMode(true);
    DWORD style=WS_CLIPCHILDREN|(mode==0?WS_OVERLAPPEDWINDOW:WS_POPUP);
    RECT r{0,0,widths[res],heights[res]};
    if(mode==0)AdjustWindowRect(&r,style,FALSE);
    else {r.right=GetSystemMetrics(SM_CXSCREEN);r.bottom=GetSystemMetrics(SM_CYSCREEN);}
    HWND win=CreateWindowW(wc.lpszClassName,L"Lomax - terreno medieval | F1: controles",style,mode?0:CW_USEDEFAULT,mode?0:CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,app,nullptr);
    if(!win)throw std::runtime_error("Error al crear la ventana.");
    gameWindow=win;movieDir=std::filesystem::path(folder)/L"intro";
    ShowWindow(win,SW_SHOW);SetForegroundWindow(win);SetFocus(win);
    if(showIntro)introPage(0);
    using Clock=std::chrono::steady_clock;
    auto prev=Clock::now(), next=prev;
    double accumulator=0;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return 0;TranslateMessage(&m);DispatchMessageW(&m);}
        if(gameClosed)return 0;
        auto now=Clock::now();
        if(resetClock){prev=next=now;accumulator=0;resetClock=false;}
        if(now<next){MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD(std::ceil(std::chrono::duration<double,std::milli>(next-now).count())),QS_ALLINPUT);continue;}
        double dt=std::min(0.1,std::chrono::duration<double>(now-prev).count());prev=now;
        next+=std::chrono::nanoseconds(1000000000/fps);if(next<now)next=now;
        if(GetForegroundWindow()==win){
            pad.pump();if(gameClosed)return 0;
            if(screen!=Screen::Game){
                frontButton(pad.pause,pad.select,pad.press);
                if(screen!=Screen::Game){
                    accumulator+=dt;
                    while(accumulator>=1./50){
                        accumulator-=1./50;
                        if(screen==Screen::Intro)advanceIntro(false);
                        if(screen==Screen::Title)demoStep();
                    }
                    cx=std::clamp(hero.x-viewWidth()/2,0.,double(std::max(0,terrain.width-viewWidth())));
                    cy=std::clamp(hero.y-168,0.,double(std::max(0,terrain.height-240)));
                }
                InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);continue;
            }
            if(boss.won && pad.pause){freshGame();screen=Screen::Title;continue;}
            if(pad.pause){paused=!paused;audio.pause(mute||paused||helpVisible);jumpQueued=false;clearInput();}
            if(!helpVisible && !paused){
                jumpQueued=std::min(2,jumpQueued+pad.crossPresses);shotQueued|=pad.shoot;useQueued|=pad.action;
                reserveQueued|=pad.reserve;selectQueued|=pad.select;
            }
            int move=std::clamp(int(key(VK_RIGHT)||key('D'))-int(key(VK_LEFT)||key('A'))+pad.axis(),-1,1);
            int vertical=std::clamp(int(key(VK_DOWN)||key('S'))-int(key(VK_UP)||key('W'))+pad.axis(true),-1,1);
            bool held=key(VK_SPACE)||key('K')||pad.button(SDL_CONTROLLER_BUTTON_A);
            if(helpVisible||paused){accumulator=0;InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);continue;}
            {
                accumulator+=dt;
                while(accumulator>=1./50){
                    simulate(move,vertical,jumpQueued,held,key(VK_SHIFT)||pad.button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER),key('L')||pad.button(SDL_CONTROLLER_BUTTON_X));
                    jumpQueued=std::max(0,jumpQueued-1);accumulator-=1./50;
                }
                cx=std::clamp(hero.x-viewWidth()/2,0.,double(std::max(0,terrain.width-viewWidth())));
                double targetY=std::clamp(hero.y-168,0.,double(std::max(0,terrain.height-240)));
                cy+=std::clamp(targetY-cy,-180*dt,180*dt);

            }
        }else {pad.pump();accumulator=0;jumpQueued=false;clearInput();}
        if(!IsIconic(win)){InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);}
    }
}
}
namespace lomax_game {
void playEffect(unsigned id){audio.playEffect(id);}
void discardScene(){layers.discard();}
}
int WINAPI WinMain(HINSTANCE app,HINSTANCE,LPSTR,int) {
    SetProcessDPIAware();
    HRESULT apartment=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int result=1;
    try{result=launch(app);}catch(const std::exception& e){MessageBoxA(nullptr,e.what(),"Lomax",MB_ICONERROR);}

    introMovie.stop();if(SUCCEEDED(apartment))CoUninitialize();
    setDisplayMode(false);return result;
}
