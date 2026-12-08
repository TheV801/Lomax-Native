#pragma once
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <string>
#include <vector>
#include <array>
#include <algorithm>

struct Gamepad {
    SDL_GameController* device=nullptr;
    bool ready=false,press=false,action=false,select=false,pause=false,shoot=false,reserve=false;
    void start(){
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5,"1");
        ready=SDL_Init(SDL_INIT_GAMECONTROLLER)==0;
        connect();pump();
    }
    struct Controller {
        SDL_GameController* handle;
        SDL_JoystickID id;
        unsigned held=0;
    };
    std::vector<Controller> controllers;
    unsigned edges=0;int crossPresses=0;
    void connect(){
        for(int i=0;i<SDL_NumJoysticks();++i){
            auto id=SDL_JoystickGetDeviceInstanceID(i);
            if(!SDL_IsGameController(i) || std::any_of(controllers.begin(),controllers.end(),
                [id](const Controller& c){return c.id==id;}))continue;
            if(auto* h=SDL_GameControllerOpen(i)){
                controllers.push_back({h,id,0});
                if(!device || SDL_GameControllerGetType(h)==SDL_CONTROLLER_TYPE_PS5)device=h;
            }
        }
    }
    void pump(){
        crossPresses=0;press=action=select=pause=shoot=reserve=false;
        if(!ready)return;
        edges=0;
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_CONTROLLERDEVICEADDED){connect();continue;}
            if(e.type==SDL_CONTROLLERDEVICEREMOVED){
                auto it=std::find_if(controllers.begin(),controllers.end(),[&](const Controller& c){return c.id==e.cdevice.which;});
                if(it!=controllers.end()){
                    if(device==it->handle)device=nullptr;
                    SDL_GameControllerClose(it->handle);controllers.erase(it);
                    if(!device && !controllers.empty())device=controllers.front().handle;
                }
            }
            if(e.type==SDL_CONTROLLERBUTTONDOWN && e.cbutton.button<32){
                for(auto& c:controllers)if(c.id==e.cbutton.which){
                    if(e.cbutton.button==SDL_CONTROLLER_BUTTON_A)++crossPresses;
                    device=c.handle;edges|=1u<<e.cbutton.button;break;
                }
            }
            if(e.type==SDL_CONTROLLERAXISMOTION && std::abs(int(e.caxis.value))>10000)
                for(auto& c:controllers)if(c.id==e.caxis.which)device=c.handle;
        }
        for(auto& c:controllers){
            unsigned held=0;
            for(int b=0;b<SDL_CONTROLLER_BUTTON_MAX;++b)
                if(SDL_GameControllerGetButton(c.handle,static_cast<SDL_GameControllerButton>(b)))held|=1u<<b;
            unsigned down=held & ~c.held;
            if(down){edges|=down;device=c.handle;}
            c.held=held;
        }
        press=edges&(1u<<SDL_CONTROLLER_BUTTON_A);
        if(press && !crossPresses)crossPresses=1;
        action=edges&(1u<<SDL_CONTROLLER_BUTTON_X);
        select=edges&(1u<<SDL_CONTROLLER_BUTTON_BACK);
        pause=edges&(1u<<SDL_CONTROLLER_BUTTON_START);
        shoot=edges&(1u<<SDL_CONTROLLER_BUTTON_B);
        reserve=edges&(1u<<SDL_CONTROLLER_BUTTON_Y);
    }
    bool button(SDL_GameControllerButton b)const{return device && SDL_GameControllerGetButton(device,b);}
    int axis(bool vertical=false)const{
        if(!device)return 0;
        int d=int(button(vertical?SDL_CONTROLLER_BUTTON_DPAD_DOWN:SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
             -int(button(vertical?SDL_CONTROLLER_BUTTON_DPAD_UP:SDL_CONTROLLER_BUTTON_DPAD_LEFT));
        int a=SDL_GameControllerGetAxis(device,vertical?SDL_CONTROLLER_AXIS_LEFTY:SDL_CONTROLLER_AXIS_LEFTX);
        return d?d:int(a>9000)-int(a< -9000);
    }
    std::wstring status()const{
        if(!ready)return L"Entrada de mando no disponible";
        if(!device)return L"Mando: esperando conexion";
        const char* utf8=SDL_GameControllerName(device);
        std::wstring name=L"Mando";
        if(utf8){int n=MultiByteToWideChar(CP_UTF8,0,utf8,-1,nullptr,0);if(n>0){name.resize(n);MultiByteToWideChar(CP_UTF8,0,utf8,-1,name.data(),n);name.pop_back();}}
        name+=L" | ";
        if(button(SDL_CONTROLLER_BUTTON_A))return name+L"Cruz: salto";
        if(button(SDL_CONTROLLER_BUTTON_B))return name+L"Circulo: lanzar casco";
        if(button(SDL_CONTROLLER_BUTTON_X))return name+L"Cuadrado: habilidad";
        if(button(SDL_CONTROLLER_BUTTON_Y))return name+L"Triangulo: casco extra";
        if(button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))return name+L"R1: correr";
        if(axis())return name+(axis()>0?L"Derecha":L"Izquierda");
        if(axis(true))return name+(axis(true)>0?L"Abajo":L"Arriba");
        if(button(SDL_CONTROLLER_BUTTON_START))return name+L"Options: pausa";
        if(button(SDL_CONTROLLER_BUTTON_BACK))return name+L"Create: seleccionar habilidad";
        return name+L"en reposo";
    }
    void stop(){for(auto& c:controllers)SDL_GameControllerClose(c.handle);controllers.clear();device=nullptr;if(ready)SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);ready=false;}
    ~Gamepad(){stop();}
};
