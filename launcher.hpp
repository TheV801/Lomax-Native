// Included by the Win32 frontend inside its private namespace.
constexpr wchar_t configKey[]=L"Software\\LomaxNative";
const wchar_t* const optionNames[]={L"FrameRateIndex",L"DisplayMode",L"Resolution",L"Aspect",L"MostrarPresentacion"};
constexpr unsigned defaults[]={2,0,1,0,1},counts[]={7,3,8,5,2};
DWORD option(int i){
    DWORD n=defaults[i],size=sizeof(n);
    if(RegGetValueW(HKEY_CURRENT_USER,configKey,optionNames[i],RRF_RT_REG_DWORD,nullptr,&n,&size)!=ERROR_SUCCESS || n>=counts[i])return defaults[i];
    return n;
}
void loadOptions(){fps=frameRates[option(0)];mode=option(1);res=option(2);aspect=option(3);showIntro=option(4)!=0;}
std::wstring discFolder(){
    wchar_t path[32768]{};DWORD size=sizeof(path);
    if(RegGetValueW(HKEY_CURRENT_USER,configKey,L"DiscFolder",RRF_RT_REG_SZ,nullptr,path,&size)!=ERROR_SUCCESS)return {};
    return path;
}
HANDLE child=nullptr;
std::wstring folderChoice;
void folderLabel(HWND d){SetDlgItemTextW(d,107,folderChoice.empty()?L"Selecciona la carpeta con el CUE y los 25 BIN.":folderChoice.c_str());}
void persist(HWND d){
    for(int i=0;i<5;++i){
        DWORD v=i==4?IsDlgButtonChecked(d,106)==BST_CHECKED:DWORD(SendDlgItemMessageW(d,101+i,CB_GETCURSEL,0,0));
        if(v>=counts[i] || RegSetKeyValueW(HKEY_CURRENT_USER,configKey,optionNames[i],REG_DWORD,&v,sizeof(v))!=ERROR_SUCCESS)
            throw std::runtime_error("No se pudo guardar la configuracion.");
    }
    if(RegSetKeyValueW(HKEY_CURRENT_USER,configKey,L"DiscFolder",REG_SZ,folderChoice.c_str(),DWORD((folderChoice.size()+1)*sizeof(wchar_t)))!=ERROR_SUCCESS)
        throw std::runtime_error("No se pudo guardar la carpeta.");
}
void startChild(HWND d){
    if(folderChoice.empty()){
        folderChoice=lomax::chooseDiscFolder(d).wstring();folderLabel(d);
        if(folderChoice.empty())return;
    }
    lomax::openDisc(folderChoice);persist(d);
    wchar_t exe[32768]{};if(!GetModuleFileNameW(nullptr,exe,32768))throw std::runtime_error("Ruta del programa no disponible.");
    std::wstring cmd=L"\""+std::wstring(exe)+L"\" --play";
    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
    pad.stop();
    if(!CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi)){
        pad.start();throw std::runtime_error("No se pudo abrir el juego.");
    }
    CloseHandle(pi.hThread);child=pi.hProcess;
    ShowWindow(d,SW_MINIMIZE);
}
HBRUSH panelBrush(){static HBRUSH brush=CreateSolidBrush(RGB(215,234,249));return brush;}
void paintHeader(HWND d){
    PAINTSTRUCT ps{};auto dc=BeginPaint(d,&ps);
    RECT r{};GetClientRect(d,&r);FillRect(dc,&r,panelBrush());
    RECT band{0,0,294,38};MapDialogRect(d,&band);band.right=r.right;
    for(int y=0;y<band.bottom;++y){
        int k=100*y/std::max<LONG>(1,band.bottom);
        RECT row{0,y,r.right,y+1};
        SetDCBrushColor(dc,RGB(25+k/5,45+k/3,99+k/2));FillRect(dc,&row,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    RECT trim{0,band.bottom-3,r.right,band.bottom};SetDCBrushColor(dc,RGB(245,182,54));FillRect(dc,&trim,(HBRUSH)GetStockObject(DC_BRUSH));
    HFONT title=CreateFontW(-band.bottom*2/3,0,0,0,FW_BOLD,TRUE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Georgia");
    auto old=SelectObject(dc,title);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,209,90));
    DrawTextW(dc,L"The Adventures of Lomax",-1,&band,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,old);DeleteObject(title);EndPaint(d,&ps);
}
INT_PTR CALLBACK settings(HWND d,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_INITDIALOG:
        populate(d,101,{L"20 FPS",L"30 FPS",L"60 FPS",L"90 FPS",L"120 FPS",L"144 FPS",L"240 FPS"},option(0));
        populate(d,102,{L"Ventana",L"Sin bordes",L"Pantalla completa"},option(1));
        populate(d,103,{L"Original (320 × 240)",L"720p",L"1080p",L"1440p",L"2K DCI",L"4K UHD",L"5K",L"8K UHD"},option(2));
        populate(d,104,{L"4:3",L"16:9",L"16:10",L"21:9",L"32:9"},option(3));
        CheckDlgButton(d,106,option(4)?BST_CHECKED:BST_UNCHECKED);
        folderChoice=discFolder();folderLabel(d);SetTimer(d,1,50,nullptr);return TRUE;
    case WM_PAINT:paintHeader(d);return TRUE;
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:
        SetTextColor((HDC)wp,RGB(25,42,83));SetBkColor((HDC)wp,RGB(215,234,249));return (INT_PTR)panelBrush();
    case WM_TIMER:
        if(child){
            if(WaitForSingleObject(child,0)==WAIT_OBJECT_0){
                CloseHandle(child);child=nullptr;pad.start();
                ShowWindow(d,SW_RESTORE);SetForegroundWindow(d);SetFocus(GetDlgItem(d,IDOK));
            }
        }else{pad.pump();auto status=pad.status();wchar_t prev[256]{};GetDlgItemTextW(d,105,prev,256);if(status!=prev)SetDlgItemTextW(d,105,status.c_str());}
        return TRUE;
    case WM_CLOSE: if(!child)EndDialog(d,0);else ShowWindow(d,SW_MINIMIZE);return TRUE;
    case WM_COMMAND:
        if(child){ShowWindow(d,SW_MINIMIZE);return TRUE;}
        try{
            switch(LOWORD(wp)){
            case IDOK:startChild(d);return TRUE;
            case IDCANCEL:EndDialog(d,0);return TRUE;
            case 108:{auto p=lomax::chooseDiscFolder(d);if(!p.empty()){folderChoice=p.wstring();folderLabel(d);}return TRUE;}
            }
        }catch(const std::exception& e){MessageBoxA(d,e.what(),"Lomax",MB_ICONERROR);return TRUE;}
    }
    return FALSE;
}
