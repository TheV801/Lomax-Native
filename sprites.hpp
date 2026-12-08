#pragma once
#include "map.hpp"
#include <array>
#include <algorithm>
#include <map>
#include <string>

namespace lomax {
inline unsigned le16(const unsigned char* p){return p[0]+256u*p[1];}
struct Piece {int x,y,w,h; Bytes pixels;std::array<std::uint32_t,256> colors{};bool helmetLayer=false;};
using Pose=std::vector<Piece>;
struct Bounds {
    int left=-9,top=-41,right=9,bottom=-1;
    bool hits(double x,double y,const Bounds& b,double bx,double by)const{
        return x+left<=bx+b.right && x+right>=bx+b.left && y+top<=by+b.bottom && y+bottom>=by+b.top;
    }
};
struct Art {Bounds bounds;std::array<std::vector<Pose>,3> clips;};

inline void orient(Piece& p,unsigned flags){
    if(flags&8)for(int y=0;y<p.h;++y)std::reverse(p.pixels.begin()+y*p.w,p.pixels.begin()+(y+1)*p.w);
    if(flags&16)for(int y=0;y<p.h/2;++y)for(int x=0;x<p.w;++x)
        std::swap(p.pixels[y*p.w+x],p.pixels[(p.h-1-y)*p.w+x]);
}
}
