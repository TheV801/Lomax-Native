// Native projection of the flat-shaded logo model in the PAL disc system area.
#pragma once
#include "map.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace lomax {
struct BootFace {std::array<double,3> x,y;double depth;unsigned color;};
inline std::vector<BootFace> bootFaces(const Bytes& data){
    auto word=[&](size_t p){return unsigned(data.at(p))|(unsigned(data.at(p+1))<<8);};
    auto dword=[&](size_t p){return word(p)|(word(p+2)<<16);};
    if(data.size()!=0x3278 || dword(0)!=0x41 || dword(4)!=0 || dword(8)!=1 ||
       dword(12)!=0x231c || dword(16)!=337 || dword(28)!=28 || dword(32)!=560)
        throw std::runtime_error("Modelo de arranque PAL no reconocido.");
    std::vector<BootFace> faces;
    for(size_t p=40;p<40+560*16;p+=16){
        if(data.at(p+1)!=3 || data.at(p+3)!=0x20)throw std::runtime_error("Poligono de arranque incorrecto.");
        BootFace f{};f.color=(data[p+4]<<16)|(data[p+5]<<8)|data[p+6];
        for(int j=0;j<3;++j){
            auto index=word(p+10+j*2);
            if(index>=337)throw std::runtime_error("Vertice fuera de rango.");
            size_t v=12+0x231c+index*8;
            double x=int16_t(word(v)),y=int16_t(word(v+2)),z=int16_t(word(v+4));
            f.x[j]=x;f.y[j]=.91*y-.415*z;f.depth+=-.91*z-.415*y;
        }
        faces.push_back(f);
    }
    std::stable_sort(faces.begin(),faces.end(),[](const auto& a,const auto& b){return a.depth<b.depth;});
    return faces;
}
}
