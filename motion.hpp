#pragma once
#include "map.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace lomax {
// Height profile within a 16-pixel terrain block. Calibrated by continuity
// at the boundaries between consecutive slope codes in the medieval map.
inline double surface(unsigned code,double x) {
    switch(code) {
        case 0xc0: case 0xc8: return 16;
        case 0xe0: return x/2;
        case 0xd0: return 8+x/2;
        case 0xd8: return 16-x/2;
        case 0xe8: return 8-x/2;
        case 0xf0: return x;
        default: return std::numeric_limits<double>::infinity();
    }
}
inline double landing(const Map& map,double x,double top,double bottom) {
    int column=int(x)/16;
    for(int row=std::max(0,int(std::floor(top/16))-1);
        row<=std::min(map.height/16-1,int(std::floor(bottom/16)));++row) {
        double y=row*16+surface(map.surfaces[row*(map.width/16)+column],x-column*16);
        if(y>=top && y<=bottom)return y;
    }
    return std::numeric_limits<double>::infinity();
}
struct Hero {
    double x=64,y=0,vy=0;
    bool grounded=false,left=false;
    unsigned ticks=0;
    int pose=0;
    void reset(const Map& map) {
        *this=Hero{};
        y=landing(map,x,0,map.height);
        if(!std::isfinite(y))throw std::runtime_error("Falta el suelo inicial.");
        grounded=true;
    }
    void step(const Map& map,int direction,bool jump) {
        constexpr double dt=1./120;
        if(direction)left=direction<0;
        x=std::clamp(x+direction*168*dt,0.,double(map.width-1));
        if(jump && grounded){vy=-330;grounded=false;}
        if(grounded) {
            double floor=landing(map,x,y-2,y+2);
            if(std::isfinite(floor))y=floor;
            else grounded=false;
        }
        if(!grounded) {
            vy+=840*dt;
            double next=y+vy*dt;
            double floor=vy>=0?landing(map,x,y,next):std::numeric_limits<double>::infinity();
            if(std::isfinite(floor)){y=floor;vy=0;grounded=true;}
            else y=next;
        }
        int nextPose=grounded?(direction?1:0):2;
        ticks=pose==nextPose?ticks+1:0;
        pose=nextPose;
        if(y>map.height+64)reset(map);
    }
};
}
