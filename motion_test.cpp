#include "motion.hpp"
#include <iostream>

int main() {
    // A flat ledge, a gap and a lower ledge. No retail data in the fixture.
    lomax::Map map{320,160,{},lomax::Bytes(20*10,0)};
    for(int x=0;x<20;++x){
        if(x<6)map.surfaces[4*20+x]=0xc0;
        if(x>=8)map.surfaces[5*20+x]=0xc8;
    }
    for(int rate:{20,30,60,90,120,144,240}){
        lomax::Hero hero;hero.reset(map);
        if(hero.y!=80)return 1;
        int ticks=0,credit=0,landingTick=-1;
        for(int frame=0;frame<rate*2;++frame){
            credit+=120;
            while(credit>=rate){
                hero.step(map,ticks<120?1:0,ticks==0);
                if(hero.grounded && landingTick==-1)landingTick=ticks;
                credit-=rate;++ticks;
            }
        }
        if(ticks!=240 || landingTick!=98 || !hero.grounded || hero.y!=96 || std::abs(hero.x-232)>1e-8){
            std::cerr<<"Unexpected trajectory: "<<rate<<" fps, landing tick "<<landingTick<<"\n";
            return 1;
        }
    }
}
