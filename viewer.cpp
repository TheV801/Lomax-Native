#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include "map.hpp"

namespace {
constexpr int frameRates[]={20,30,60,90,120,144,240};
constexpr int widths[]={320,1280,1920,2560,2048,3840,5120,7680};
constexpr int heights[]={240,720,1080,1440,1080,2160,2880,4320};
constexpr double aspects[]={4./3,16./9,16./10,21./9,32./9};
int fps=60,mode=0,res=1,aspect=0;
lomax::Map terrain;
double cx=0,cy=320;
bool exclusive=false;
// One indexed pixel instead of four bytes of color; GDI expands the palette.
struct IndexedBitmap { BITMAPINFOHEADER header{}; RGBQUAD colors[256]{}; };
IndexedBitmap indexed;
bool held[4]{};
bool moving(){return held[0]!=held[1] || held[2]!=held[3];}
int arrow(WPARAM key) {
    switch(key) {
    case VK_LEFT: return 0;
    case VK_RIGHT: return 1;
    case VK_UP: return 2;
    case VK_DOWN: return 3;
    default: return -1;
    }
}

void populate(HWND dialog,int id,std::initializer_list<const wchar_t*> choices,int selected) {
    for(auto item:choices) SendDlgItemMessageW(dialog,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(item));
    SendDlgItemMessageW(dialog,id,CB_SETCURSEL,selected,0);
}
INT_PTR CALLBACK settings(HWND dialog,UINT msg,WPARAM wp,LPARAM) {
    if(msg==WM_INITDIALOG) {
        populate(dialog,101,{L"20 FPS",L"30 FPS",L"60 FPS",L"90 FPS",L"120 FPS",L"144 FPS",L"240 FPS"},2);
        populate(dialog,102,{L"Ventana",L"Sin bordes",L"Pantalla completa"},0);
        populate(dialog,103,{L"Base del visor (320 x 240)",L"720p",L"1080p",L"1440p",L"2K DCI (2048 x 1080)",L"4K UHD",L"5K",L"8K UHD"},1);
        populate(dialog,104,{L"4:3",L"16:9",L"16:10",L"21:9",L"32:9"},0);
        return TRUE;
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
    StretchDIBits(dc,left,top,dw,dh,int(cx),int(cy),viewWidth(),240,terrain.indices.data(),reinterpret_cast<const BITMAPINFO*>(&indexed),DIB_RGB_COLORS,SRCCOPY);
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_PAINT){PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);draw(w,dc);EndPaint(w,&ps);return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_KEYDOWN && wp==VK_ESCAPE){DestroyWindow(w);return 0;}
    if(msg==WM_KEYDOWN || msg==WM_KEYUP){
        int i=arrow(wp);
        if(i>=0){held[i]=(msg==WM_KEYDOWN);return 0;}
    }
    if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !wp)){
        for(bool& key:held)key=false;
    }
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
int launch(HINSTANCE app) {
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
    lomax::Bytes world(1310488);
    for(size_t i=0;i<world.size();i+=2048) {
        disc.seekg((13742LL+i/2048)*2352+24);
        disc.read(reinterpret_cast<char*>(&world[i]),std::min<size_t>(2048,world.size()-i));
    }
    terrain=lomax::firstTerrain(world);
    auto& info=indexed.header;info.biSize=sizeof(info);info.biWidth=terrain.width;
    info.biHeight=-terrain.height;info.biPlanes=1;info.biBitCount=8;info.biCompression=BI_RGB;
    info.biClrUsed=256;
    for(unsigned i=0;i<256;++i){
        auto rgb=terrain.palette[i];
        indexed.colors[i]={BYTE(rgb),BYTE(rgb>>8),BYTE(rgb>>16),0};
    }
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
    HWND win=CreateWindowW(wc.lpszClassName,L"Lomax - terreno medieval | Flechas: camara | Esc: salir",style,mode?0:CW_USEDEFAULT,mode?0:CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,app,nullptr);
    if(!win)throw std::runtime_error("Error al crear la ventana.");
    ShowWindow(win,SW_SHOW);
    using Clock=std::chrono::steady_clock;
    auto prev=Clock::now(), next=prev;
    const auto interval=std::chrono::nanoseconds(1000000000/fps);
    bool wasMoving=false;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return 0;TranslateMessage(&m);DispatchMessageW(&m);}
        if(!moving() || IsIconic(win) || GetForegroundWindow()!=win){
            wasMoving=false;
            // Sleep until keyboard/paint/window messages instead of repainting an idle view.
            WaitMessage();
            continue;
        }
        auto now=Clock::now();
        if(!wasMoving){
            next=now;
            prev=now-interval;
            wasMoving=true;
        }
        if(now<next){
            MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD(std::ceil(std::chrono::duration<double,std::milli>(next-now).count())),QS_ALLINPUT);
            continue;
        }
        double dt=std::min(0.1,std::chrono::duration<double>(now-prev).count());
        prev=now;
        next=std::max(now,next+interval);
        int oldX=int(cx),oldY=int(cy);
        cx=std::clamp(cx+200*dt*(int(held[1])-int(held[0])),0.,double(terrain.width-viewWidth()));
        cy=std::clamp(cy+200*dt*(int(held[3])-int(held[2])),0.,double(terrain.height-240));
        if(int(cx)!=oldX || int(cy)!=oldY){
            InvalidateRect(win,nullptr,FALSE);
            UpdateWindow(win);
        }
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
