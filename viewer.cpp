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
#include "sprites.hpp"

namespace {
constexpr int frameRates[]={20,30,60,90,120,144,240};
constexpr int widths[]={320,1280,1920,2560,2048,3840,5120,7680};
constexpr int heights[]={240,720,1080,1440,1080,2160,2880,4320};
constexpr double aspects[]={4./3,16./9,16./10,21./9,32./9};
int fps=60,mode=0,res=1,aspect=0;
lomax::Map terrain,trees,towers;
Gamepad pad;
bool helpVisible=false;
bool key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
lomax::Hero hero;
lomax::Art art;
std::vector<std::uint32_t> viewport;
bool freeCamera=false,jumpQueued=false;
double cx=0,cy=320;
bool exclusive=false;
BITMAPINFO bitmap{};

void populate(HWND dialog,int id,std::initializer_list<const wchar_t*> choices,int selected) {
    for(auto item:choices) SendDlgItemMessageW(dialog,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(item));
    SendDlgItemMessageW(dialog,id,CB_SETCURSEL,selected,0);
}
INT_PTR CALLBACK settings(HWND dialog,UINT msg,WPARAM wp,LPARAM) {
    if(msg==WM_INITDIALOG) {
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
    int canvasW=std::min(w,widths[res]), canvasH=std::min(h,heights[res]);
    double scale=std::min(double(canvasW)/viewWidth(),double(canvasH)/240);
    int dw=int(viewWidth()*scale),dh=int(240*scale);
    int left=(w-dw)/2,top=(h-dh)/2;
    RECT bars[]={{0,0,w,top},{0,top+dh,w,h},{0,top,left,top+dh},{left+dw,top,w,top+dh}};
    for(auto& bar:bars)FillRect(dc,&bar,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    SetStretchBltMode(dc,COLORONCOLOR);
    int vw=viewWidth(), camX=int(cx), camY=int(cy);
    constexpr unsigned clear=0xff000000u;
    for(int y=0;y<240;++y){
        int fy=std::clamp(y+camY/6,0,towers.height-1);
        int ty=std::clamp(y+camY/3,0,trees.height-1);
        for(int x=0;x<vw;++x){
            unsigned px=terrain.rgb[(camY+y)*terrain.width+camX+x];
            if(px==clear)px=trees.rgb[ty*trees.width+(camX/2+x)%trees.width];
            if(px==clear)px=towers.rgb[fy*towers.width+(camX/4+x)%towers.width];
            if(px==clear)px=0x302148u; // Provisional sky behind the disc layers.
            viewport[y*vw+x]=px;
        }
    }
    const auto& clip=art.clips[hero.pose];
    size_t frame=hero.pose==2?std::min<size_t>(hero.ticks/4,clip.size()-1):(hero.ticks/(hero.pose?4:6))%clip.size();
    for(const auto& part:clip[frame]){
        for(int y=0;y<part.h;++y)for(int x=0;x<part.w;++x){
            int dx=int(hero.x)+(hero.left?-part.x-x-1:part.x+x)-camX;
            int dy=int(hero.y)+part.y+y-camY;
            unsigned index=part.pixels[y*part.w+x];
            if(index && dx>=0 && dx<vw && dy>=0 && dy<240)viewport[dy*vw+dx]=art.colors[index];
        }
    }
    StretchDIBits(dc,left,top,dw,dh,0,0,vw,240,viewport.data(),&bitmap,DIB_RGB_COLORS,SRCCOPY);
    if(helpVisible){
        RECT box{left+8,top+8,std::min(left+dw,left+570),std::min(top+dh,top+180)};
        FillRect(dc,&box,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        InflateRect(&box,-6,-4);SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
        std::wstring guide=L"CONTROLES  |  Pausa\nCorrer: flechas o A/D | cruceta o stick izquierdo\nSaltar: Espacio, W o Arriba | Cruz (mantener para ganar altura)\nCamara libre: F2 | Create. Mover con flechas, WASD o mando.\nReiniciar: R | Triangulo. Salir: Esc.\nCerrar ayuda: F1 | Options\n"+pad.status();
        DrawTextW(dc,guide.c_str(),-1,&box,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
    }
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_PAINT){PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);draw(w,dc);EndPaint(w,&ps);return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_KEYDOWN && wp==VK_ESCAPE){DestroyWindow(w);return 0;}
    if(msg==WM_KEYDOWN && !(lp&(1LL<<30))){
        if(wp==VK_F1){helpVisible=!helpVisible;jumpQueued=false;}
        if((wp==VK_SPACE || wp==VK_UP || wp=='W') && !freeCamera && !helpVisible)jumpQueued=true;
        if(wp==VK_F2){freeCamera=!freeCamera;jumpQueued=false;}
        if(wp=='R'){hero.reset(terrain);jumpQueued=false;}
    }
    if(msg==WM_KILLFOCUS)jumpQueued=false;
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
int launch(HINSTANCE app) {
    pad.start();
    if(DialogBoxParamW(app,MAKEINTRESOURCEW(1),nullptr,settings,0)!=IDOK)return 0;
    wchar_t path[32768]={};OPENFILENAMEW dlg{};dlg.lStructSize=sizeof(dlg);dlg.lpstrFile=path;dlg.nMaxFile=32768;
    dlg.lpstrTitle=L"Selecciona el BIN de la pista 01 de Lomax PAL";dlg.lpstrFilter=L"Pista 01 (*.bin)\0*.bin\0";
    dlg.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&dlg))return 0;
    const std::filesystem::path source(path);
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
    auto medieval=readWorld(13742,1310488);
    auto colors=lomax::stageColors(medieval);
    terrain=lomax::firstTerrain(medieval);
    trees=lomax::decodeLayer(medieval,11,&colors);
    towers=lomax::decodeLayer(medieval,12,&colors);
    lomax::buildRock(terrain);
    art=lomax::heroArt(readWorld(13183,1003820));
    hero.reset(terrain);
    viewport.resize(viewWidth()*240);
    auto& info=bitmap.bmiHeader;info.biSize=sizeof(info);info.biWidth=viewWidth();
    info.biHeight=-240;info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
    WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=app;wc.lpszClassName=L"LomaxTerrain";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc))throw std::runtime_error("Error al registrar la ventana.");
    if(mode==2) {
        DEVMODEW dm{};dm.dmSize=sizeof(dm);dm.dmPelsWidth=widths[res];dm.dmPelsHeight=heights[res];dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT;
        if(ChangeDisplaySettingsW(&dm,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL)throw std::runtime_error("El monitor no admite esta resolucion a pantalla completa.");
        exclusive=true;
    }
    DWORD style=mode==0?WS_OVERLAPPEDWINDOW:WS_POPUP;
    RECT r{0,0,widths[res],heights[res]};
    if(mode==0)AdjustWindowRect(&r,style,FALSE);
    else {r.right=GetSystemMetrics(SM_CXSCREEN);r.bottom=GetSystemMetrics(SM_CYSCREEN);}
    HWND win=CreateWindowW(wc.lpszClassName,L"Lomax - terreno medieval | Flechas: correr | Espacio: saltar | F2: camara | R: reiniciar",style,mode?0:CW_USEDEFAULT,mode?0:CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,app,nullptr);
    if(!win)throw std::runtime_error("Error al crear la ventana.");
    ShowWindow(win,SW_SHOW);
    using Clock=std::chrono::steady_clock;
    auto prev=Clock::now(), next=prev;
    double accumulator=0;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return 0;TranslateMessage(&m);DispatchMessageW(&m);}
        auto now=Clock::now();
        if(now<next){MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD(std::ceil(std::chrono::duration<double,std::milli>(next-now).count())),QS_ALLINPUT);continue;}
        double dt=std::min(0.1,std::chrono::duration<double>(now-prev).count());prev=now;
        next+=std::chrono::nanoseconds(1000000000/fps);if(next<now)next=now;
        if(GetForegroundWindow()==win){
            pad.pump();
            if(pad.help){helpVisible=!helpVisible;jumpQueued=false;}
            if(!helpVisible && pad.camera){freeCamera=!freeCamera;jumpQueued=false;}
            if(!helpVisible && pad.reset){hero.reset(terrain);jumpQueued=false;}
            if(!helpVisible && !freeCamera && pad.press)jumpQueued=true;
            int move=std::clamp(int(key(VK_RIGHT)||key('D'))-int(key(VK_LEFT)||key('A'))+pad.axis(),-1,1);
            int vertical=std::clamp(int(key(VK_DOWN)||key('S'))-int(key(VK_UP)||key('W'))+pad.axis(true),-1,1);
            bool held=key(VK_SPACE)||key(VK_UP)||key('W')||pad.button(SDL_CONTROLLER_BUTTON_A);
            if(helpVisible){accumulator=0;InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);continue;}
            if(!freeCamera){
                accumulator+=dt;
                while(accumulator>=1./50){
                    hero.step(terrain,move,jumpQueued,held);
                    jumpQueued=false;accumulator-=1./50;
                }
                cx=std::clamp(hero.x-viewWidth()/2,0.,double(terrain.width-viewWidth()));
                cy=std::clamp(hero.y-168,0.,double(terrain.height-240));
            }else{
                cx=std::clamp(cx+200*dt*move,0.,double(terrain.width-viewWidth()));
                cy=std::clamp(cy+200*dt*vertical,0.,double(terrain.height-240));
            }
        }else {pad.pump();accumulator=0;jumpQueued=false;}
        if(!IsIconic(win)){InvalidateRect(win,nullptr,FALSE);UpdateWindow(win);}
    }
}
}
int WINAPI WinMain(HINSTANCE app,HINSTANCE,LPSTR,int) {
    SetProcessDPIAware();
    int result=1;
    try{result=launch(app);}catch(const std::exception& e){MessageBoxA(nullptr,e.what(),"Lomax",MB_ICONERROR);}
    if(exclusive)ChangeDisplaySettingsW(nullptr,0);
    return result;
}
