#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#include <shobjidl.h>
#endif
namespace lomax {
namespace fs=std::filesystem;
struct Disc {std::array<fs::path,25> files;};
inline Disc openDisc(const fs::path& folder){
    fs::path cue;
    for(const auto& e:fs::directory_iterator(folder)){
        auto ext=e.path().extension().string();
        for(auto& c:ext)if(c>='A' && c<='Z')c=char(c-'A'+'a');
        if(e.is_regular_file() && ext==".cue"){
            if(!cue.empty())throw std::runtime_error("Selecciona una carpeta con un solo CUE.");
            cue=e.path();
        }
    }
    if(cue.empty())throw std::runtime_error("Falta el CUE en la carpeta seleccionada.");
    std::ifstream in(cue);Disc out{};std::set<fs::path> seen;
    size_t count=0;bool track=false,index=false;
    std::string line;
    constexpr unsigned sizes[]={37514400,31535616,32300016,31497984,32020128,31432128,29315328,32956224,32923296,33127920,29084832,34971888,11882304,12011664,11675328,31592064,32076576,30223200,19422816,18623136,20271888,28797888,12778416,10762752,32956224};
    while(std::getline(in,line)){
        if(line.compare(0,3,"\xEF\xBB\xBF")==0)line.erase(0,3);
        std::istringstream row(line);std::string op;row>>op;
        if(op=="FILE"){
            std::string name,type;row>>std::quoted(name)>>type;
            auto p=fs::u8path(name);
            if((count && !index)||count>=25||p.empty()||p.has_parent_path()||type!="BINARY")
                throw std::runtime_error("Se requiere un BIN independiente por pista.");
            auto file=folder/p;
            if(!fs::is_regular_file(file)||fs::file_size(file)!=sizes[count]||!seen.insert(fs::canonical(file)).second)
                throw std::runtime_error("Falta o no coincide el BIN de la pista "+std::to_string(count+1)+".");
            out.files[count++]=file;track=false;index=false;
        }else if(op=="TRACK"){
            unsigned number=0;std::string mode;row>>number>>mode;
            if(!count||track||number!=count||mode!=(count==1?"MODE2/2352":"AUDIO"))
                throw std::runtime_error("Orden o formato de pistas incorrecto.");
            track=true;
        }else if(op=="INDEX"){
            unsigned id=0;std::string time;row>>id>>time;
            if(!track||id>1||(id==1 && (index||time!=(count==1?"00:00:00":"00:02:00"))))
                throw std::runtime_error("Indice CUE incompatible con la edicion PAL.");
            if(id==1)index=true;
        }
    }
    if(count!=25||!index)throw std::runtime_error("El disco europeo requiere 25 pistas.");
    return out;
}
#ifdef _WIN32
inline fs::path chooseDiscFolder(HWND owner=nullptr){
    HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    IFileOpenDialog* dlg=nullptr;
    auto hr=CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg));
    fs::path result;
    if(SUCCEEDED(hr)){
        DWORD options=0;hr=dlg->GetOptions(&options);
        if(SUCCEEDED(hr))hr=dlg->SetOptions(options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
        dlg->SetTitle(L"Selecciona la carpeta del disco europeo (CUE y 25 BIN)");
        if(SUCCEEDED(hr))hr=dlg->Show(owner);
        IShellItem* item=nullptr;
        if(SUCCEEDED(hr))hr=dlg->GetResult(&item);
        if(item){PWSTR path=nullptr;hr=item->GetDisplayName(SIGDN_FILESYSPATH,&path);
            if(path){result=path;CoTaskMemFree(path);}item->Release();}
        dlg->Release();
    }
    if(SUCCEEDED(init))CoUninitialize();
    if(FAILED(hr)&&hr!=HRESULT_FROM_WIN32(ERROR_CANCELLED))throw std::runtime_error("Error al abrir el selector de carpeta.");
    return result;
}
#endif
}
