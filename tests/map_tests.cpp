#include "../map.hpp"
#include <cstdint>
#include <iostream>
#include <stdexcept>

using lomax::Bytes;
void put16(Bytes& b, std::size_t p, unsigned n){
    b.at(p)=n>>8; b.at(p+1)=n&255;
}
void put32(Bytes& b, std::size_t p, std::uint32_t n){
    put16(b,p,n>>16); put16(b,p+2,n&65535);
}
void append(Bytes& w, std::uint32_t tag, const Bytes& b){
    auto p=w.size(); w.resize(p+8);
    put32(w,p,tag); put32(w,p+4,static_cast<std::uint32_t>(b.size()));
    w.insert(w.end(),b.begin(),b.end());
}
void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){
    try{
        Bytes head(1032), table(16), layout((396/2)*(80/2)*3), cells(4*64), world;
        put32(head,0,396); put32(head,4,80);
        head[522]=31;  // Fully red, 15-bit little endian.
        head[525]=124; // Fully blue.
        for(unsigned i=0;i<4;++i){
            put16(table,4*i,i);
            for(unsigned j=0;j<64;++j)cells[i*64+j]=(i+j)%4;
        }
        const auto blocks=(396/2)*(80/2);
        layout[blocks*2]=200;
        layout[blocks*3-1]=225;
        auto raw=lomax::decodeMap(396,80,layout);
        check(raw.columns==198 && raw.rows==40,"block grid");
        check(raw.blocks.front()==0 && raw.blocks.back()==0,"block plane");
        check(raw.attributes.front()==200 && raw.attributes.back()==225,"raw attribute plane");
        Bytes odd{0,1,201,0};
        auto padded=lomax::decodeMap(2,2,odd);
        check(padded.blocks[0]==1 && padded.attributes[0]==201,"padded MAP");
        bool badLayout=false;
        try{lomax::decodeMap(396,80,Bytes(blocks*2));}catch(const std::runtime_error&){badLayout=true;}
        check(badLayout,"missing attribute plane accepted");
        append(world,0x48454144,head); append(world,0x54544142,table);
        append(world,0x4d415020,layout); append(world,0x43454c4c,cells);
        auto map=lomax::firstTerrain(world);
        check(map.width==3168 && map.height==640,"size");
        check(map.indices.size()==std::size_t(map.width)*map.height && map.width%4==0,"DIB stride");
        check(map.palette[0]==0 && map.palette[1]==0xff0000 && map.palette[2]==0x0000ff,"palette");
        for(int y=0;y<map.height;++y)for(int x=0;x<map.width;++x){
            unsigned tile=((x/8)%2)*2+(y/8)%2;
            unsigned pixel=(y%8)*8+x%8;
            check(map.indices[y*map.width+x]==(tile+pixel)%4,"tile or pixel order");
        }
        world.pop_back();
        bool rejected=false;
        try{lomax::firstTerrain(world);}catch(const std::runtime_error&){rejected=true;}
        check(rejected,"truncated map accepted");
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
