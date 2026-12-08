#pragma once
#include "map.hpp"
#include <array>
#include <map>
#include <string>

namespace lomax {
inline unsigned le16(const unsigned char* p){return p[0]+256u*p[1];}
struct Piece {int x,y,w,h; Bytes pixels;};
using Pose=std::vector<Piece>;
struct Bounds {
    int left=-9,top=-41,right=9,bottom=-1;
    bool hits(double x,double y,const Bounds& b,double bx,double by)const{
        return x+left<=bx+b.right && x+right>=bx+b.left && y+top<=by+b.bottom && y+bottom>=by+b.top;
    }
};
struct Art {Bounds bounds;std::array<std::vector<Pose>,3> clips;std::array<std::uint32_t,256> colors;};

inline Art heroArt(const Bytes& world) {
    Bytes script,head;
    std::map<unsigned,Bytes> banks;
    for(size_t pos=0;pos<world.size();) {
        if(world.size()-pos<8)throw std::runtime_error("Bloque de actor truncado.");
        const auto tag=be32(&world[pos]),len=be32(&world[pos+4]);
        pos+=8;
        if(len>world.size()-pos)throw std::runtime_error("Longitud de actor incorrecta.");
        const auto first=world.begin()+pos,last=first+len;
        if(tag==0x4e4d5920 && script.empty())script.assign(first,last);
        if(tag==0x48454144 && head.empty())head.assign(first,last);
        if(tag==0x414e494d && len>=12)banks[le16(&world[pos+8])+1].assign(first,last);
        pos+=len;
    }
    if(head.size()<520 || script.size()<16 || std::string(script.begin()+2,script.begin()+6)!="Hero")
        throw std::runtime_error("Faltan los recursos del protagonista.");
    Art art{};
    for(unsigned i=0;i<256;++i){
        auto c=le16(&head[8+2*i]);
        auto channel=[c](int shift){return ((c>>shift)&31)*255/31;};
        art.colors[i]=(channel(0)<<16)|(channel(5)<<8)|channel(10);
    }
    for(size_t pos=16;pos+8<=script.size();) {
        std::string name(script.begin()+pos,script.begin()+pos+4);
        auto len=le16(&script[pos+4]);
        if(len>script.size()-pos-8 || len<20)break;
        int clip=name=="1ATS"?0:name==" NUR"?1:name=="1PMJ"?2:-1;
        if(clip>=0) {
            Pose pose;
            for(size_t r=pos+28;r+8<=pos+8+len;r+=8) {
                unsigned bank=script[r],frame=script[r+1];
                if(frame && bank<128) {
                    const auto& b=banks.at(bank);
                    if(frame>le16(&b[4]) || le16(&b[6])!=0)throw std::runtime_error("Fotograma no reconocido.");
                    size_t at=12;
                    for(unsigned f=1;f<=frame;++f){
                        if(at+8>b.size())throw std::runtime_error("Sprite truncado.");
                        int w=le16(&b[at]),h=le16(&b[at+2]);
                        size_t size=size_t(w)*h;
                        if(size>b.size()-at-8)throw std::runtime_error("Imagen de actor truncada.");
                        if(f==frame){
                            int x=int(std::int16_t(le16(&script[r+2])))+int(le16(&b[at+4]));
                            int y=int(std::int16_t(le16(&script[r+4])))+int(le16(&b[at+6]));
                            pose.push_back({x,y,w,h,Bytes(b.begin()+at+8,b.begin()+at+8+size)});
                        }
                        at=(at+8+size+3)&~size_t(3);
                    }
                }
                if((script[r+6]&128) && !pose.empty()){
                    art.clips[clip].push_back(std::move(pose));pose={};
                }
            }
        }
        pos+=len+8;
        if(!art.clips[2].empty())break;
    }
    for(const auto& clip:art.clips)if(clip.empty())throw std::runtime_error("Falta una animacion.");
    return art;
}
}
