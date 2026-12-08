#include "medieval.hpp"
#include <iostream>
#include <stdexcept>
using namespace lomax;
void check(bool valid,const char* name){if(!valid)throw std::runtime_error(name);}
int main(){
    Piece p{0,0,3,2,Bytes{1,2,3,4,5,6}};
    orient(p,24);check(p.pixels==Bytes({6,5,4,3,2,1}),"burst orientation");
    orient(p,24);check(p.pixels==Bytes({1,2,3,4,5,6}),"orientation round trip");
    check(rgb555(31)==255 && rgb555(31<<10)==0xff0000,"world RGB channels");
    Spawn ship{59,537,30},rock{60,282,127};Hero bait;AirshipFight fight;
    bait.x=90;bait.y=200;
    bool sawReturn=false,sawDive=false;
    for(unsigned t=1;t<1500 && !fight.won;++t){
        fight.step(ship,rock,bait,t);
        sawReturn|=fight.reflected;sawDive|=ship.type==BossDive;
    }
    check(sawReturn && sawDive && fight.won,"airship encounter");
    Spawn platform{47,100,200};platform.args={80,48,3,10,0};
    moveActor(platform,20);
    check(platform.x==platform.homeX+platform.dx && platform.y==platform.homeY+platform.dy &&
          platform.dx!=0 && platform.dy!=0,"moving platform displacement");
    Hero owner;owner.x=80;owner.y=100;
    HelmetFlight shot;shot.launch(owner);
    for(int i=0;i<17;++i)check(!shot.step(owner),"early return");
    check(shot.x>owner.x && !shot.returning,"outbound");
    owner.x-=20;
    for(int i=0;i<50 && shot.active;++i)shot.step(owner);
    check(!shot.active,"helmet returns to moving owner");
    Bounds enemyBox{-9,-24,9,-3},heroBox;
    check(heroBox.hits(80,100,enemyBox,98,100),"edge contact");
    check(!heroBox.hits(80,100,enemyBox,99,100),"horizontal separation");
    check(!heroBox.hits(80,100,enemyBox,80,40),"vertical separation");
    Map map{640,256,{},Bytes(40*16),{}};
    for(int i=0;i<40;++i)map.surfaces[11*40+i]=0xc0;
    for(int x=0;x<16;++x){
        check(profile(0xd8,x)==15-x/2 && profile(0xe8,x)==7-x/2,"uphill");
        check(profile(0xe0,x)==x/2 && profile(0xd0,x)==8+x/2,"downhill");
        check(profile(0xf0,x)==x && profile(0xf8,x)==15-x,"45 degrees");
    }
    for(bool held:{false,true}){
        double expectedX=-1,expectedPeak=-1;int expectedLanding=-1;
        for(int fps:{20,30,60,90,120,144,240}){
            Hero h;h.reset(map);
            double peak=h.y;int landed=-1,credit=0,tick=0;
            for(int frame=0;frame<fps*2;++frame){
                credit+=50;
                while(credit>=fps){
                    h.step(map,1,tick==24,held && tick>=24);
                    if(tick==0)check(h.vx==.125,"run acceleration");
                    if(tick>24 && h.grounded && landed<0)landed=tick;
                    peak=std::min(peak,h.y);++tick;credit-=fps;
                }
            }
            if(expectedX<0){expectedX=h.x;expectedPeak=peak;expectedLanding=landed;}
            check(h.x==expectedX && peak==expectedPeak && landed==expectedLanding && landed>24,"frame rate dependence");
            check(held?peak<145:peak>165,"variable height jump");
        }
    }
    map.rgb.assign(map.width*map.height,0xff000000u);
    // A marked floating ledge, 16 pixels thick, with a solid vertical side.
    for(int x=96;x<144;++x){
        map.surfaces[8*40+x/16]=0xc0;
        for(int y=144;y<160;++y)map.rgb[y*map.width+x]=0;
    }
    buildRock(map);
    Hero h;h.reset(map);h.x=112;h.y=192;h.step(map,0,true,true);
    for(int i=0;i<12;++i){h.step(map,0,false,true);check(h.y>=191,"ceiling penetration");}
    h.x=85;h.y=161;h.vx=4;h.grounded=false;h.vy=0;
    for(int i=0;i<3;++i)h.step(map,1,false);
    check(h.x+6<96,"wall penetration");
    std::cout<<"PAL profiles, short/held jumps, frame rates, wall and ceiling passed.\n";
}
