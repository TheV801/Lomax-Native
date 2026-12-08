#pragma once
#include "encounter.hpp"
namespace lomax {
inline void moveActor(Spawn& a,unsigned tick){
    double t=tick,phase=(t+a.homeX)/32.;
    int x=a.homeX,y=a.homeY;
    switch(a.type){
    case 23:case 47:case 48:
        x+=int(a.args[0]*std::sin((t+a.args[4])*std::max(1,a.args[2])/300.));
        y+=int(a.args[1]*std::sin((t+a.args[4])*std::max(1,a.args[3])/300.));break;
    case 53:case 54:
        x+=int(a.args[0]*std::sin((t+a.args[4])/40.));
        y+=int(a.args[1]*(1-std::cos((t+a.args[4])/40.))*.5);break;
    case 12:case 36: x+=int(32*std::sin(phase/2));y+=int(5*std::sin(phase));break;
    case 26:case 27:
        if(a.timer){unsigned age=tick-a.timer;if(age<120)y+=int(std::min(220.,age*age*.05));else a.timer=0;}break;
    case 28:case 11:y+=int(7*std::sin(phase));break;
    case Hench:{
        // A jump has its own animation in MEDIEVAL.WLD. Keep the landing at the authored spot.
        double air=lift(a,tick);
        x+=int(air*.25)*(a.homeX&1?1:-1);break;
    }
    case 50:x+=int(55*std::sin(phase));break;
    case 63:x+=int(19*std::sin(phase));y+=int(8*std::cos(phase));break;
    case 29:case 44:y-=int(20*(1+std::sin(phase)));break;
    case 49:x+=int((a.timer?52:28)*std::sin(a.timer?2*phase:phase));break;
    case 15:x+=int(28*std::sin(phase));break;
    case 22:x+=int(48*std::sin(phase));y+=int(12*std::cos(phase));break;
    case 45:
        if(a.timer){
            unsigned age=tick-a.timer;
            if(age<=200)y-=std::min(192,int(age)*2);
            else if(age<296)y-=192-int(age-200)*2;
            else a.timer=0;
        }
        break;
    case 46:y-=int(std::fmod(t+a.homeX,160.));break;
    default:return;
    }
    a.dx=x-a.x;a.dy=y-a.y;a.x=x;a.y=y;
}
struct AirshipFight{
    int health=4,delay=75,invulnerable=0,dives=0;
    bool launched=false,reflected=false,won=false;
    double x=0,y=0,vx=0,vy=0;
    void aim(double tx,double ty,double speed){
        double dx=tx-x,dy=ty-y,d=std::max(1.,std::hypot(dx,dy));
        vx=dx/d*speed;vy=dy/d*speed;
    }
    void impact(){--health;invulnerable=24;launched=false;delay=50;won=health==0;}
    // Missiles ricochet off the arena rock. In the second phase lure the diving ship into it.
    bool step(Spawn& ship,const Spawn& rock,const Hero& h,unsigned tick){
        if(won)return false;
        if(invulnerable)--invulnerable;
        if(health>2){
            ship.x=ship.homeX+int(44*std::sin(tick/47.));
            ship.y=ship.homeY+int(9*std::sin(tick/27.));
            if(!launched && --delay<=0){
                x=ship.x;y=ship.y;aim(h.x,h.y-22,4.5);launched=true;reflected=false;
            }
            if(launched){
                if(reflected)aim(ship.x,ship.y,7);
                x+=vx;y+=vy;
                if(!reflected && std::abs(x-rock.x)<20 && y>=rock.y-59 && y<=rock.y+3)reflected=true;
                if(reflected && std::hypot(ship.x-x,ship.y-y)<20)impact();
                else if(!reflected && std::hypot(h.x-x,h.y-20-y)<17){launched=false;delay=40;return true;}
                else if(x<0||x>1000||y>500||y< -80){launched=false;delay=40;}
            }
        }else{
            ship.type=BossDive;
            if(!launched){
                if(delay>0){--delay;ship.y+=std::clamp(ship.homeY-ship.y,-4,4);ship.x+=std::clamp(ship.homeX-ship.x,-5,5);}
                else{x=ship.x;y=ship.y;aim(h.x,h.y-22,5);launched=true;++dives;}
            }else{
                x+=vx;y+=vy;ship.x=int(x);ship.y=int(y);
                if(std::abs(x-rock.x)<45 && y>=rock.y-84 && y<=rock.y+12){impact();return false;}
                if(y>=h.y+40||x<12||x>880||y>320){launched=false;delay=90;}
                return std::abs(h.x-x)<34 && std::abs(h.y-20-y)<28;
            }
        }
        return false;
    }
};
}
