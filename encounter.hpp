#pragma once
#include "scene.hpp"
#include <cmath>
namespace lomax {
enum ObjectKind : unsigned {Pot=2,Hench=3,Spring=17,Finish=33,Checkpoint=34,Exit=35,
    Freed=100,Broken,Pickup,Bridge,ActiveCheckpoint,Removed,AirMissile,BossDive,Blast,FallenTree,FishBubble,BalloonBomb};
inline bool hazard(unsigned id){return (id>=37 && id<=39)||(id>=56 && id<=58)||id==66;}
inline bool enemy(unsigned id){return id==50||id==Hench||id==29||id==44||id==49||id==15||id==22;}
inline bool platform(unsigned id){return id==23||id==26||id==27||id==28||id==47||id==48||id==Bridge||(id>=11 && id<=14)||id==36||id==45||id==46||(id>=51 && id<=54)||id==FallenTree;}
inline double lift(const Spawn& o,unsigned tick){
    if(o.type!=Hench)return 0;
    double t=(tick+o.homeX%85)%85;
    return t<40?0:.1*(t-40)*(85-t);
}
struct HelmetFlight {
    bool active=false,returning=false;
    double x=0,y=0;int direction=1,age=0;
    void launch(const Hero& h){
        active=true;returning=false;age=0;direction=h.left?-1:1;x=h.x;y=h.y-21;
    }
    bool step(const Hero& h){
        if(!active)return false;
        if(++age>=18)returning=true;
        if(!returning){x+=direction*7;return false;}
        double dx=h.x-x,dy=h.y-21-y,d=std::hypot(dx,dy);
        if(d<=9){active=false;return true;}
        x+=9*dx/d;y+=9*dy/d;return false;
    }
};
}
