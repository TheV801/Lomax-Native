#pragma once
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <string>
#include <algorithm>

struct Gamepad {
    SDL_GameController* device=nullptr;
    bool ready=false,press=false,action=false,select=false,pause=false,shoot=false,reserve=false;
    void start(){
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5,"1");
        ready=SDL_Init(SDL_INIT_GAMECONTROLLER)==0;
        pump();
    }
    void connect(){
        for(int i=0;!device && i<SDL_NumJoysticks();++i)
            if(SDL_IsGameController(i))device=SDL_GameControllerOpen(i);
    }
    void pump(){
        press=action=select=pause=shoot=reserve=false;
        if(!ready)return;
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_CONTROLLERDEVICEADDED)connect();
            if(!device)continue;
            auto id=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(device));
            if(e.type==SDL_CONTROLLERDEVICEREMOVED && e.cdevice.which==id){
                SDL_GameControllerClose(device);device=nullptr;connect();
            }
            if(e.type==SDL_CONTROLLERBUTTONDOWN && e.cbutton.which==id){
                switch(e.cbutton.button){
                    case SDL_CONTROLLER_BUTTON_B:shoot=true;break;
                    case SDL_CONTROLLER_BUTTON_Y:reserve=true;break;
                    case SDL_CONTROLLER_BUTTON_X:action=true;break;
                    case SDL_CONTROLLER_BUTTON_A:press=true;break;
                    case SDL_CONTROLLER_BUTTON_BACK:select=true;break;
                    case SDL_CONTROLLER_BUTTON_START:pause=true;break;
                }
            }
        }
        if(!device)connect();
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
    ~Gamepad(){if(device)SDL_GameControllerClose(device);if(ready)SDL_Quit();}
};
