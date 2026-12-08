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
};
inline unsigned be16(const unsigned char* p) { return unsigned(p[0]) * 256 + p[1]; }
inline std::uint32_t be32(const unsigned char* p) { return (std::uint32_t(be16(p)) << 16) + be16(p+2); }

inline Map firstTerrain(const Bytes& world) {
    Bytes head, table, layout, cells;
    for (std::size_t i=0; i<world.size();) {
        if (world.size()-i<8) throw std::runtime_error("Cabecera truncada.");
        auto tag=be32(&world[i]), n=be32(&world[i+4]);
        i+=8;
        if (n>world.size()-i) throw std::runtime_error("Bloque truncado.");
        Bytes* out=nullptr;
        switch(tag) {
            case 0x48454144: out=&head; break;   // HEAD
            case 0x54544142: out=&table; break;  // TTAB
            case 0x4d415020: out=&layout; break; // MAP
            case 0x43454c4c: out=&cells; break;  // CELL
        }
        if (out && out->empty()) out->assign(world.begin()+i,world.begin()+i+n);
        i+=n;
    }
    if (head.size()<1032) throw std::runtime_error("Falta la paleta.");
    unsigned w=be32(head.data()), h=be32(head.data()+4);
    if (w!=396 || h!=80 || layout.size()!=3*w*h/4 || table.size()%16 || cells.size()%64)
        throw std::runtime_error("Mapa medieval no reconocido.");
    Map map{int(w*8), int(h*8),std::vector<std::uint32_t>(w*h*64),
            Bytes(layout.begin()+w*h/2, layout.end())};
    std::uint32_t palette[256];
    for (unsigned i=0;i<256;++i) {
        const auto* p=&head[520+2*i];
        unsigned color=p[0]+256u*p[1];
        auto channel=[color](unsigned bits){return ((color>>bits)&31u)*255u/31u;};
        palette[i]=(channel(0)<<16)|(channel(5)<<8)|channel(10);
    }
    palette[0]=0; // Empty terrain; background layers are still under study.
    for (unsigned ty=0;ty<h;++ty) for (unsigned tx=0;tx<w;++tx) {
        unsigned block=be16(&layout[2*((ty/2)*(w/2)+tx/2)]);
        if (block>=table.size()/16) throw std::runtime_error("Indice TTAB incorrecto.");
        unsigned tile=be16(&table[block*16+4*((tx%2)*2+ty%2)]);
        if (tile>=cells.size()/64) throw std::runtime_error("Indice CELL incorrecto.");
        for (unsigned y=0;y<8;++y) for (unsigned x=0;x<8;++x) {
            auto index=cells[tile*64+y*8+x];
            map.rgb[(ty*8+y)*map.width+tx*8+x]=palette[index];
        }
    }
    return map;
}
}
