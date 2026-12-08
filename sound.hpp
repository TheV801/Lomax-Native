#pragma once
#include "map.hpp"
#include <algorithm>
#include <cmath>
#include <string>
namespace lomax {
struct Sample {unsigned hz=0;std::vector<short> pcm;};
inline Sample readVag(const unsigned char* data,size_t len){
    if(len<48||be32(data)!=0x56414770)throw std::runtime_error("VAG invalido.");
    unsigned size=be32(data+12),hz=be32(data+16);
    if(size>len-48 || size%16 || !hz || hz>96000)throw std::runtime_error("VAG truncado.");
    constexpr int factors[][2]={{0,0},{60,0},{115,-52},{98,-55},{122,-60}};
    int previous=0,older=0;Sample result{hz,{}};
    for(unsigned i=0;i<size;i+=16){
        const auto* block=data+48+i;
        unsigned filter=block[0]>>4,shift=block[0]&15;
        if(filter>4 || shift>12)throw std::runtime_error("Bloque ADPCM invalido.");
        for(int j=0;j<28;++j){
            int n=(block[2+j/2]>>(4*(j%2)))&15;
            int sample=(n<8?n:n-16)*(4096>>shift)+(previous*factors[filter][0]+older*factors[filter][1]+32)/64;
            older=previous;previous=std::clamp(sample,-32768,32767);
            result.pcm.push_back(static_cast<short>(previous));
        }
        if(block[1]&1)break;
    }
    return result;
}
inline Sample effect(const Bytes& bank,const std::string& name){
    for(size_t i=0;i+8<=bank.size();){
        unsigned n=be32(&bank[i+4]);i+=8;
        if(n<48 || n>bank.size()-i)break;
        std::string id(bank.begin()+i+32,bank.begin()+i+48);id.resize(id.find('\0')==id.npos?16:id.find('\0'));
        if(id==name)return readVag(&bank[i],n);
        i+=n;
    }
    throw std::runtime_error("Efecto ausente.");
}
}
