#pragma once
#include "scene.hpp"
namespace lomax {
inline Map warningScreen(const Bytes& bytes){
    if(bytes.size()!=327700 || le16(bytes.data())!=16 || le16(&bytes[4])!=2 ||
       le16(&bytes[16])!=640 || le16(&bytes[18])!=256)throw std::runtime_error("Pantalla de aviso PAL incorrecta.");
    Map m{640,256,std::vector<std::uint32_t>(640*256),{},{}};
    for(size_t i=0;i<m.rgb.size();++i){
        // Unlike the WLD palette words the TIM stores PlayStation VRAM colors.
        unsigned c=le16(&bytes[20+2*i]);
        m.rgb[i]=rgb555(((c&31)<<10)|(c&992)|((c>>10)&31));
    }
    return m;
}
}
