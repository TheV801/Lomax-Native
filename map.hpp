#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>
#include <cstddef>

namespace lomax {
using Bytes = std::vector<unsigned char>;
struct Map {
    int width, height;
    std::vector<std::uint32_t> rgb;
    Bytes surfaces;
    Bytes rock; // Vertical thickness below each authored surface sample.
};
inline unsigned be16(const unsigned char* p) { return unsigned(p[0]) * 256 + p[1]; }
inline std::uint32_t be32(const unsigned char* p) { return (std::uint32_t(be16(p)) << 16) + be16(p+2); }

inline unsigned rgb555(unsigned color){
    auto channel=[color](unsigned shift){return ((color>>shift)&31u)*255u/31u;};
    return (channel(10)<<16)|(channel(5)<<8)|channel(0);
}
inline Map decodeLayer(const Bytes& world,unsigned layer,const Bytes* stagePalette=nullptr) {
    Bytes head, table, layout, cells;
    unsigned current=~0u;
    for (std::size_t i=0; i<world.size();) {
        if (world.size()-i<8) throw std::runtime_error("Cabecera truncada.");
        auto tag=be32(&world[i]), n=be32(&world[i+4]);
        i+=8;
        if (n>world.size()-i) throw std::runtime_error("Bloque truncado.");
        Bytes* out=nullptr;
        switch(tag) {
            case 0x48454144: ++current;if(current==layer)out=&head; break;   // HEAD
            case 0x54544142: if(current==layer)out=&table; break;  // TTAB
            case 0x4d415020: if(current==layer)out=&layout; break; // MAP
            case 0x43454c4c: out=&cells; break;  // CELL
        }
        if (out && out->empty()) out->assign(world.begin()+i,world.begin()+i+n);
        i+=n;
    }
    if (head.size()<1032) throw std::runtime_error("Falta la paleta.");
    unsigned w=be32(head.data()), h=be32(head.data()+4);
    if (!w || !h || w>1024 || h>512 || w%2 || h%2 || layout.size()!=((3*w*h/4+3)&~3u) || table.size()%16 || cells.size()%64)
        throw std::runtime_error("Mapa medieval no reconocido.");
    Map map{int(w*8), int(h*8),std::vector<std::uint32_t>(w*h*64),
            Bytes(layout.begin()+w*h/2, layout.end()),{}};
    const auto& colors=stagePalette?*stagePalette:head;
    if(colors.size()<2056)throw std::runtime_error("Paletas incompletas.");
    std::uint32_t palette[1024];
    for(unsigned i=0;i<1024;++i){
        unsigned color=colors[8+2*i]+256u*colors[9+2*i];
        palette[i]=rgb555(color);
    }
    for (unsigned ty=0;ty<h;++ty) for (unsigned tx=0;tx<w;++tx) {
        unsigned block=be16(&layout[2*((ty/2)*(w/2)+tx/2)]);
        if (block>=table.size()/16) throw std::runtime_error("Indice TTAB incorrecto.");
        unsigned entry=block*16+4*((tx%2)*2+ty%2);
        unsigned tile=be16(&table[entry]),flags=table[entry+2];
        if (tile>=cells.size()/64) throw std::runtime_error("Indice CELL incorrecto.");
        for (unsigned y=0;y<8;++y) for (unsigned x=0;x<8;++x) {
            auto index=cells[tile*64+((flags&64)?7-y:y)*8+((flags&32)?7-x:x)];
            map.rgb[(ty*8+y)*map.width+tx*8+x]=index?palette[256*(flags&3)+index]:0xff000000u;
        }
    }
    return map;
}
inline Map firstTerrain(const Bytes& world){return decodeLayer(world,0);}
inline Bytes stageColors(const Bytes& world){
    for(size_t i=0;i+8<=world.size();){
        unsigned n=be32(&world[i+4]);
        if(n>world.size()-i-8)break;
        if(be32(&world[i])==0x48454144 && n>=5128)
            return Bytes(world.begin()+i+8,world.begin()+i+8+5128);
        i+=8+n;
    }
    throw std::runtime_error("Falta la paleta medieval.");
}
}
