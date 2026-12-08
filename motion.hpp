#pragma once
#include "map.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace lomax {
constexpr double noFloor=std::numeric_limits<double>::infinity();
// SLES-00451, floor query at 0x80019ac0. The low three bits are material.
inline int profile(unsigned code,int x){
    x&=15;
    switch((code>>4)&3){
        case 0:return 16;
        case 1:return 8+((code&8)?7-x/2:x/2);
        case 2:return (code&8)?7-x/2:x/2;
        default:return (code&8)?15-x:x;
    }
}
inline double landing(const Map& m,double x,double top,double bottom){
    int px=std::clamp(int(x),0,m.width-1);
    for(int row=std::max(0,int(std::floor(top/16))-1);row<=std::min(m.height/16-1,int(std::floor(bottom/16)));++row){
        unsigned code=m.surfaces[row*(m.width/16)+px/16];
        int y=row*16+profile(code,px);
        if((code&192)==192 && y>=top && y<=bottom)return y;
    }
    return noFloor;
}
// Only pixels directly below a marked support can form its sides and underside.
// Ignore detached scenery, and stop at the first transparent pixel below the top.
inline void buildRock(Map& m){
    m.rock.assign(size_t(m.width)*m.height,0);
    for(int y=0;y<m.height;y+=16)for(int x=0;x<m.width;++x){
        unsigned code=m.surfaces[(y/16)*(m.width/16)+x/16];
        if((code&192)!=192)continue;
        int top=y+profile(code,x);
        for(int py=top;py<m.height && m.rgb[py*m.width+x]!=0xff000000u;++py)m.rock[py*m.width+x]=1;
    }
    // Thin hanging decorations below ledges share the foreground palette.
    // They must not seal a traversable passage under an overhead platform.
    for(int y=0;y<m.height;++y){
        int x=0;
        while(x<m.width){
            int begin=x;
            while(x<m.width && m.rock[y*m.width+x])++x;
            if(x-begin<8)std::fill(m.rock.begin()+y*m.width+begin,m.rock.begin()+y*m.width+x,0);
            while(x<m.width && !m.rock[y*m.width+x])++x;
        }
    }
}
inline bool solid(const Map& m,int x,int y){
    return x>=0 && y>=0 && x<m.width && y<m.height && !m.rock.empty() && m.rock[y*m.width+x];
}
struct Hero{
    double x=64,y=0,vx=0,vy=0,boost=0;
    bool grounded=false,left=false,springRise=false;
    unsigned ticks=0;
    int pose=0;
    int spawnX=64,spawnY=0;
    void reset(const Map& m){
        int sx=spawnX,sy=spawnY;*this=Hero{};spawnX=sx;spawnY=sy;x=sx;y=landing(m,x,sy,m.height);
        if(!std::isfinite(y))throw std::runtime_error("Falta el suelo inicial.");
        grounded=true;
    }
    // Velocities are in source pixels per simulation update.
    void step(const Map& m,int dir,bool pressed,bool held=false,bool running=true){
        constexpr int half=6,height=31;
        if(dir)left=dir<0;
        double target=dir*(running?(grounded?4.:3.):2.);
        double change=dir?.125:(grounded?.125:.0625);
        vx+=std::clamp(target-vx,-change,change);
        double nextX=std::clamp(x+vx,double(half),double(m.width-half-1));
        int sign=nextX>=x?1:-1;
        for(int edge=int(x)+sign*half;edge!=int(nextX)+sign*half;){
            edge+=sign;
            bool wall=false;
            for(int py=int(y)-height+2;py<int(y)-(grounded?9:2);++py)
                if(solid(m,edge,py)){wall=true;break;}
            if(wall && !springRise){nextX=edge-sign*(half+1);vx=0;break;}
        }
        x=nextX;
        if(pressed && grounded){springRise=false;grounded=false;vy=-4;boost=38912./65536;}
        else if(!held)boost=0;
        else if(!grounded && boost>0){boost=std::max(0.,boost-.03125);vy-=boost;}
        if(grounded){
            const double limit=std::ceil(std::abs(vx))+1;
            double floor=landing(m,x,y-limit,y+limit);
            if(std::isfinite(floor))y=floor;else grounded=false;
        }
        if(!grounded){
            vy=std::min(6.,vy+.375);
            double next=y+vy;
            if(vy<0){
                for(int py=int(std::floor(y))-height-1;!springRise && py>=int(std::floor(next))-height;--py){
                    bool hit=false;
                    for(int px=int(x)-half;px<=int(x)+half;++px)if(solid(m,px,py)){hit=true;break;}
                    if(hit){next=py+1+height;vy=0;boost=0;break;}
                }
            }else{
                springRise=false;
                double floor=landing(m,x,y,next);
                if(std::isfinite(floor)){next=floor;vy=0;grounded=true;boost=0;}
            }
            y=next;
        }
        int p=grounded?(std::abs(vx)>.2?1:0):2;
        ticks=p==pose?ticks+1:0;pose=p;
        if(y>m.height+64)reset(m);
    }
};
}
