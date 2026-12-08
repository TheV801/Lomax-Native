#define NOMINMAX
#include <windows.h>
#include "../gamepad.hpp"
#include <cstdio>

int main(){
    Gamepad pad;pad.start();
    if(!pad.ready)return 1;
    auto attach=[](){return SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,6,SDL_CONTROLLER_BUTTON_MAX,0);};
    int first=attach(),second=attach();
    if(first<0 || second<0)return 2;
    pad.pump();
    SDL_Joystick* other=SDL_JoystickOpen(second);
    if(!other)return 3;
    auto* controller=SDL_GameControllerFromInstanceID(SDL_JoystickInstanceID(other));
    if(!controller)return 4;
    for(auto button:{SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_A}){
        auto bind=SDL_GameControllerGetBindForButton(controller,button);
        if(bind.bindType!=SDL_CONTROLLER_BINDTYPE_BUTTON)return 5;
        SDL_JoystickSetVirtualButton(other,bind.value.button,1);pad.pump();
        if(pad.device!=controller || (button==SDL_CONTROLLER_BUTTON_START && !pad.pause) ||
           (button==SDL_CONTROLLER_BUTTON_BACK && !pad.select) || (button==SDL_CONTROLLER_BUTTON_A && !pad.press))return 6;
        pad.pump();if(pad.pause||pad.select||pad.press)return 7;
        SDL_JoystickSetVirtualButton(other,bind.value.button,0);pad.pump();
    }
    SDL_JoystickClose(other);SDL_JoystickDetachVirtual(second);pad.pump();
    SDL_JoystickDetachVirtual(first);pad.pump();
    puts("Start, Back and Cross accepted from second controller, once per press.");
}
