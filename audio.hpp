#pragma once
#include "sound.hpp"
#include <SDL.h>
#include <filesystem>
#include <fstream>
struct Audio {
    SDL_AudioDeviceID device=0;
    std::vector<short> music;
    lomax::Sample samples[12];
    unsigned active=0;
    size_t cursor=0;
    std::uint64_t effectTime=0;
    bool playing=false;
    static void mix(void* ctx,Uint8* stream,int bytes){
        auto& a=*static_cast<Audio*>(ctx);auto* dst=reinterpret_cast<short*>(stream);
        for(int i=0;i<bytes/2;i+=2){
            int fx=0;
            if(a.playing){
                size_t k=size_t(a.effectTime/44100);
                if(k<a.samples[a.active].pcm.size()){fx=a.samples[a.active].pcm[k];a.effectTime+=a.samples[a.active].hz;}
                else a.playing=false;
            }
            for(int ch=0;ch<2;++ch){
                dst[i+ch]=static_cast<short>(std::clamp(a.music[a.cursor]/2+fx/2,-32768,32767));
                if(++a.cursor==a.music.size())a.cursor=0;
            }
        }
    }
    void start(const std::filesystem::path& path,const lomax::Bytes& bank){
        std::ifstream in(path,std::ios::binary|std::ios::ate);in.exceptions(std::ios::badbit|std::ios::failbit);
        auto size=static_cast<std::streamoff>(in.tellg())-2352*150;
        if(size<=0 || size%4)throw std::runtime_error("Pista musical invalida.");
        music.resize(static_cast<size_t>(size/2));in.seekg(2352*150);in.read(reinterpret_cast<char*>(music.data()),size); 
        const char* names[]={"JUMPX","SPIN02","THROW1","HELMRETN","HELMHIT1","OUCH","YIPPEE","POTBREAK","PICKUP4","ICONSLCT","BOUNCE1","WOODBNC1"};
        for(unsigned i=0;i<12;++i)samples[i]=lomax::effect(bank,names[i]);
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0)return;
        SDL_AudioSpec spec{};spec.freq=44100;spec.format=AUDIO_S16LSB;spec.channels=2;spec.samples=1024;spec.callback=mix;spec.userdata=this;
        device=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
        if(device)SDL_PauseAudioDevice(device,0);
    }
    void playEffect(unsigned id){if(device){SDL_LockAudioDevice(device);active=id;playing=true;effectTime=0;SDL_UnlockAudioDevice(device);}}
    void pause(bool value){if(device)SDL_PauseAudioDevice(device,value);}
    ~Audio(){if(device)SDL_CloseAudioDevice(device);}
};
