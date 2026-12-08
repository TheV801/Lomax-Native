#define NOMINMAX
#include "../disc.hpp"
#include "../gameplay.hpp"
#include <iostream>
namespace lomax_game {
void playEffect(unsigned){}
void discardScene(){}
}
namespace {
lomax::Bytes readPayload(std::ifstream& track,int sector,size_t size){
    lomax::Bytes data(size);
    for(size_t off=0;off<size;off+=2048){
        track.seekg((sector+static_cast<long long>(off/2048))*2352+24);
        track.read(reinterpret_cast<char*>(&data[off]),std::min<size_t>(2048,size-off));
    }
    return data;
}
int replay(const std::filesystem::path& folder,const std::filesystem::path& path){
    using namespace lomax_game;
    auto disc=lomax::openDisc(folder);
    std::ifstream track(disc.files[0],std::ios::binary);
    track.exceptions(std::ios::failbit|std::ios::badbit);
    medieval=readPayload(track,13742,1310488);
    loadActors(readPayload(track,13183,1003820));
    loadStage(1);
    std::ifstream input(path);
    if(!input)throw std::runtime_error("No se puede abrir la ruta de prueba.");
    unsigned steps=0,transitions=0;
    int level,dir,ticks,jump,vertical,use;
    while(input>>level>>dir>>ticks>>jump>>vertical>>use){
        if(level!=int(stage)+1 || ticks<=0 || ticks>50)throw std::runtime_error("Ruta desincronizada.");
        for(int i=0;i<ticks;++i){
            if(int(stage)+1!=level)throw std::runtime_error("Transicion antes de tiempo.");
            while(deathTicks){simulate(0,0,false,false,false);++steps;}
            shotQueued=sceneTick%24==0;reserveQueued=sceneTick%17==0;useQueued=use && !i;
            simulate(dir,vertical,jump && !i,jump!=0,true,use!=0);
            ++steps;
            if(int(stage)+1!=level){++transitions;std::cout<<"Mapa "<<stage+1<<"\n";}
        }
    }
    if(!input.eof() || stage!=10 || transitions!=9)throw std::runtime_error("Recorrido incompleto.");
    for(int i=0;i<2400 && !boss.won;++i){
        simulate(i<30?1:i<66?-1:0,0,i%95==0,i%95<20,true);++steps;
    }
    if(!boss.won)throw std::runtime_error("Dirigible sin derrotar.");
    std::cout<<"Victoria en "<<steps<<" pasos PAL.\n";return 0;
}
}
int main(int argc,char** argv){
    if(argc!=3){std::cerr<<"LomaxReplay <carpeta BIN/CUE> <medieval.inputs>\n";return 2;}
    try{return replay(argv[1],argv[2]);}
    catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
