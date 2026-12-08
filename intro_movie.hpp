#pragma once
#include <dshow.h>
#include <wrl/client.h>
#include <filesystem>
struct IntroMovie {
    Microsoft::WRL::ComPtr<IGraphBuilder> graph;
    Microsoft::WRL::ComPtr<IMediaControl> control;
    Microsoft::WRL::ComPtr<IMediaEvent> events;
    Microsoft::WRL::ComPtr<IVideoWindow> video;
    void stop(){
        if(control)control->Stop();
        if(video){video->put_Visible(OAFALSE);video->put_Owner(0);}
        video.Reset();events.Reset();control.Reset();graph.Reset();
    }
    void resize(HWND w){
        if(!video)return;
        RECT r{};GetClientRect(w,&r);
        video->SetWindowPosition(0,0,r.right,r.bottom);
    }
    bool open(HWND w,const std::filesystem::path& path){
        stop();
        if(!std::filesystem::is_regular_file(path))return false;
        if(FAILED(CoCreateInstance(CLSID_FilterGraph,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(graph.GetAddressOf()))) ||
           FAILED(graph->RenderFile(path.c_str(),nullptr)) || FAILED(graph.As(&video)) ||
           FAILED(graph.As(&control)) || FAILED(graph.As(&events)) ||
           FAILED(video->put_Owner(reinterpret_cast<OAHWND>(w))) ||
           FAILED(video->put_WindowStyle(WS_CHILD|WS_CLIPSIBLINGS))){
            stop();return false;
        }
        video->put_MessageDrain(reinterpret_cast<OAHWND>(w));resize(w);
        video->put_Visible(OATRUE);
        if(FAILED(control->Run())){stop();return false;}
        SetFocus(w);return true;
    }
    bool finished(){
        long code;LONG_PTR a,b;
        while(events && events->GetEvent(&code,&a,&b,0)==S_OK){
            events->FreeEventParams(code,a,b);
            if(code==EC_COMPLETE || code==EC_ERRORABORT || code==EC_USERABORT)return true;
        }
        return false;
    }
};
