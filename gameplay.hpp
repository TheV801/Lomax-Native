#pragma once
#include "medieval.hpp"
namespace lomax_game {
void playEffect(unsigned);
void discardScene();
inline lomax::Map terrain;
inline lomax::Hero hero;
inline lomax::Art art,spinArt,hench,gate,decoration;
inline unsigned spinTicks=0,recovery=0;
inline std::map<unsigned,lomax::Art> visuals;
inline lomax::Art jumpingEnemy,thiefWalk,thiefGrab,missile,walkArt,duckArt,rollArt,climbArt;
inline lomax::HelmetFlight shot;
inline int rope=-1;inline unsigned grabDelay=0;inline bool rolling=false;
inline bool armored=true,ducking=false,walking=false;
inline unsigned spare=0,selected=0,charges[2]={},hover=0;
inline bool shotQueued=false,useQueued=false,selectQueued=false,reserveQueued=false;
inline void clearInput(){shotQueued=useQueued=selectQueued=reserveQueued=false;}
inline const wchar_t* abilityName(){return selected?L"Flotar":L"Puente";}
inline lomax::Bytes medieval;
inline unsigned stage=0,sceneTick=0;
inline lomax::AirshipFight boss;
inline lomax::Art wizardLand,wizardTalk,sharkBite,font,hurtArt,deathArt;
inline unsigned deathTicks=0;
inline int support=-1;inline bool waterJump=false;
inline std::vector<lomax::Spawn> objects,authoredObjects;
inline void loadStage(unsigned number){
    auto next=lomax::decodeLayer(medieval,number);
    lomax::buildRock(next);
    auto entries=lomax::placements(medieval,number);
    for(auto& o:entries){
        if(o.type==24){
            double lip=lomax::landing(next,o.x,o.y-80,o.y);
            o.climbTop=std::isfinite(lip)?int(lip):o.y;
        }
    }
    auto start=std::find_if(entries.begin(),entries.end(),[](auto& obj){return obj.type==16;});
    if(start==entries.end())throw std::runtime_error("Punto inicial ausente.");
    lomax::Hero player;player.spawnX=start->x;player.spawnY=start->y;player.reset(next);
    hero=player;terrain=std::move(next);objects=std::move(entries);stage=number;sceneTick=0;spinTicks=0;
    authoredObjects=objects;deathTicks=0;boss={};support=-1;waterJump=false;discardScene();shot={};hover=recovery=0;walking=ducking=rolling=false;rope=-1;grabDelay=0;clearInput();
}
inline const lomax::Art* objectArt(const lomax::Spawn& o){
    if(o.type==30)return o.timer && o.timer<21?&wizardLand:o.timer>=21?&wizardTalk:nullptr;
    if(o.type==50 && std::abs(o.x-hero.x)<40)return &sharkBite;
    if(o.type==49)return o.timer?&thiefGrab:&thiefWalk;
    if(o.type==3)return lomax::lift(o,sceneTick)>0?&jumpingEnemy:&hench;
    if(o.type==35||o.type==33)return &gate;
    auto it=visuals.find(o.type);
    return it==visuals.end()?nullptr:&it->second;
}
inline void damage(double from){
    if(recovery || deathTicks)return;
    playEffect(5);
    hero.springRise=false;
    if(armored && !shot.active){
        armored=false;hero.vx=hero.x<from?-3:3;hero.vy=-3;hero.grounded=false;hero.boost=0;
    }else{deathTicks=32;hero.vx=hero.vy=0;shot={};}
    support=-1;
    rope=-1;grabDelay=12;hover=spinTicks=0;recovery=65;
}
inline void simulate(int move,int vertical,bool jump,bool held,bool running,bool abilityHeld=false){
    using namespace lomax;
    if(deathTicks){
        clearInput();
        if(--deathTicks==0){hero.reset(terrain);armored=true;recovery=65;support=rope=-1;}
        return;
    }
    if(boss.won){
        for(auto& o:objects)if(o.type==Blast && ++o.timer>=24)o.type=Removed;
        ++sceneTick;return;
    }
    ++sceneTick;
    for(auto& o:objects){
        moveActor(o,sceneTick);
        if(o.type==30){
            if(!o.timer && std::abs(hero.x-o.x)<124)o.timer=1;
            if(o.timer){
                double floor=landing(terrain,o.x,o.y,terrain.height);
                if(std::isfinite(floor)){
                    o.y=std::min(int(floor),o.y+3);
                    if(o.y==floor && o.timer<22)++o.timer;
                }
            }
        }
        if(o.type==49 || o.type==15){
            double floor=landing(terrain,o.x,o.homeY-4,o.homeY+4);
            if(std::isfinite(floor))o.y=int(floor);
        }
    }
    bool boostPad=false;
    if(support>=0 && size_t(support)<objects.size()){
        const auto& ride=objects[support];boostPad=jump && (ride.type==45 || ride.type==28 || ride.type==51 || ride.type==52);hero.x+=ride.dx;hero.y+=ride.dy;
    }
    support=-1;
    if(recovery)--recovery;
    if(selectQueued){if(charges[1-selected])selected=1-selected;playEffect(9);}
    if(reserveQueued && !armored && spare){--spare;armored=true;playEffect(8);}
    if(shotQueued && armored && !shot.active){shot.launch(hero);playEffect(2);}
    if(useQueued && charges[selected]){
        --charges[selected];
        if(selected){hover=70;if(!hero.grounded)hero.vy=std::min(hero.vy,-3.);}
        else objects.push_back({Bridge,int(hero.x)+(hero.left?-24:24),int(hero.y)-2});
        playEffect(11);
    }
    clearInput();
    ducking=vertical>0 && hero.grounded && !move && !jump;
    walking=move && !running && !ducking;
    rolling=false;
    if(hero.grounded && running && vertical>0 && move && std::abs(hero.vx)>=2){
        int x=std::clamp(int(hero.x),0,terrain.width-1);
        for(int row=std::max(0,int(hero.y)/16-1);row<=std::min(terrain.height/16-1,int(hero.y)/16);++row){
            auto code=terrain.surfaces[row*(terrain.width/16)+x/16];
            if((code&0xf0)==0xf0 && (code&8?move<0:move>0) && std::abs(row*16+profile(code,x)-hero.y)<=2)rolling=true;
        }
    }
    if(grabDelay)--grabDelay;
    if(rope<0 && !grabDelay && vertical<0){
        for(size_t i=0;i<objects.size();++i){
            const auto& o=objects[i];
            if((o.type==24||o.type==18) && std::abs(hero.x-o.x)<17 && hero.y>=(o.type==24?o.climbTop:o.y) && hero.y-32<=o.y+(o.type==18?144:32*o.parameter)){
                rope=int(i);hero.x=o.x;hero.boost=hero.vx=hero.vy=0;hero.grounded=false;break;
            }
        }
    }
    bool dismount=rope>=0 && jump;
    if(dismount){rope=-1;grabDelay=14;hero.grounded=true;hero.vx=move*3.;}
    if(jump && !hero.grounded && !spinTicks){spinTicks=24;playEffect(1);}
    else if(jump && hero.grounded)playEffect(0);
    const double previousY=hero.y;
    if(hover){if(abilityHeld && !hero.grounded)hero.vy=std::min(hero.vy,.3);--hover;}
    const bool fallingOut=hero.y>terrain.height+57;
    if(rope>=0){
        const auto& o=objects[size_t(rope)];
        hero.y=std::clamp(hero.y+vertical*2.5,double(o.type==24?o.climbTop:o.y),double(o.y+(o.type==18?144:32*o.parameter)+20));
        ++hero.ticks;hero.pose=2;
        if(vertical<0 && hero.y<=(o.type==24?o.climbTop:o.y)){
            double lip=landing(terrain,hero.x,hero.y-2,hero.y+2);
            if(std::isfinite(lip)){hero.y=lip;hero.grounded=true;rope=-1;grabDelay=16;}
        }
    }else hero.step(terrain,ducking?0:move,jump,held,running);
    if(fallingOut && hero.grounded && hero.y<previousY-32){shot={};armored=true;rope=-1;grabDelay=12;hover=spinTicks=0;recovery=65;}
    if(boostPad){hero.springRise=true;hero.grounded=false;hero.vy=-11;hero.boost=0;playEffect(10);}
    if(!hero.grounded && rope<0 && move && vertical<0 && hero.vy>=-2){
        // Catch a ledge with the hands and pull up only if Lomax fits above it.
        int lipX=std::clamp(int(hero.x)+move*10,7,terrain.width-8);
        double lip=landing(terrain,lipX,hero.y-43,hero.y-15);
        if(std::isfinite(lip) && !solid(terrain,lipX,int(lip)-2) &&
            !solid(terrain,lipX,int(lip)-25) && !std::isfinite(landing(terrain,hero.x,lip-3,lip+3))){
            hero.x=lipX;hero.y=lip;hero.vy=hero.boost=0;hero.grounded=true;
        }
    }
    if(hero.grounded)waterJump=false;
    if(shot.step(hero))playEffect(3);
    if(shot.active && solid(terrain,int(shot.x),int(shot.y)))shot.returning=true;
    bool advance=false;
    const Bounds body=ducking?duckArt.bounds:(spinTicks?spinArt.bounds:
        (hero.grounded?(move?(running?Bounds{-17,-35,16,-4}:walkArt.bounds):Bounds{}):Bounds{-11,-31,11,-4}));
    std::vector<Spawn> spawned;
    for(auto& o:objects){
        if(o.type==5){
            int link=o.args[1];bool inside=std::abs(hero.x-o.x)<24 && std::abs(hero.y-o.y)<64;
            if(inside && !o.timer && link>=0 && size_t(link)<authoredObjects.size() &&
               objects[link].type==Removed)objects[link]=authoredObjects[link];
            o.timer=inside?1:0;continue;
        }
        if(o.type==59 || o.type==BossDive){
            auto rock=std::find_if(objects.begin(),objects.end(),[](const Spawn& a){return a.type==60;});
            if(rock!=objects.end()){
                int old=boss.health;if(boss.step(o,*rock,hero,sceneTick))damage(o.x);
                if(old!=boss.health){if(boss.won)o.type=Removed;spawned.push_back({Blast,o.x,o.y});playEffect(4);}
            }
            continue;
        }
        if(o.type==32){
            if(hero.y>o.y+6 && hero.y<o.y+20 && hero.vy>0 && !waterJump){
                hero.vy=-7;hero.grounded=false;waterJump=true;playEffect(10);
            }else if(hero.y>o.y+32){hero.reset(terrain);shot={};armored=true;waterJump=false;recovery=65;}
            continue;
        }
        if(o.type==29 && (sceneTick+o.homeX)%130==0 && std::abs(hero.x-o.x)<230)
            spawned.push_back({FishBubble,o.x,o.y-14,hero.x<o.x?-1:1});
        if(o.type==22 && std::abs(hero.x-o.x)<150 && (sceneTick+o.homeX)%95==0)
            spawned.push_back({BalloonBomb,o.x,o.y+12});
        if(o.type==BalloonBomb){
            o.y+=std::min(6,1+int(++o.timer/5));
            if(solid(terrain,o.x,o.y)||o.timer>90){o.type=Blast;o.timer=0;continue;}
        }
        if(o.type==FishBubble){o.x+=o.parameter*2;if(++o.timer%3==0)--o.y;if(o.timer>100)o.type=Removed;}
        if(o.type==Blast){if(++o.timer>=24)o.type=Removed;continue;}
        if(o.type==Freed||o.type==Broken){if(++o.timer>=30)o.type=Removed;continue;}
        auto* a=objectArt(o);if(!a)continue;
        double y=o.y-lift(o,sceneTick);
        bool touch=body.hits(hero.x,hero.y,a->bounds,o.x,y);
        bool hit=shot.active && missile.bounds.hits(shot.x,shot.y,a->bounds,o.x,y);
        if(o.type==25 && std::abs(hero.x-o.x)<64){o.type=FallenTree;playEffect(11);}
        if(o.type==43 && (hit||touch)){o.type=Pickup;o.parameter=0;playEffect(8);continue;}
        if(o.type==BalloonBomb && (touch||hit)){if(touch)damage(o.x);o.type=Blast;o.timer=0;playEffect(4);continue;}
        if(o.type==FishBubble && (touch||hit)){if(touch && !spinTicks)damage(o.x);o.type=Removed;continue;}
        if(platform(o.type) && move && vertical<0 && !hero.grounded && hero.vy>=-2){
            double top=y+a->bounds.top;
            double edge=o.x+(move>0?a->bounds.left:a->bounds.right);
            if((edge-hero.x)*move>=0 && (edge-hero.x)*move<13 && hero.y>=top+12 && hero.y<=top+43){
                hero.x=edge+move*3;hero.y=top;hero.vx=hero.vy=0;hero.grounded=true;support=int(&o-objects.data());
            }
        }
        if(enemy(o.type)||o.type==Pot){
            if(hit || (touch && (spinTicks||rolling))){
                if(hit)shot.returning=true;
                if(o.type==Pot){o.type=Pickup;playEffect(7);}
                else if(o.type==15||o.type==22){o.type=Blast;playEffect(4);}
                else{if(o.type==49 && o.timer)spawned.push_back({Pickup,o.x,int(y),0});
                    o.type=Freed;o.y=int(y);playEffect(6);}
                o.timer=0;
            }else if(touch && o.type==49 && !o.timer && !recovery && armored && !shot.active){
                o.timer=sceneTick;damage(o.x);
            }else if(touch && enemy(o.type))damage(o.x);
        }else if(o.type==Pickup && touch){
            if(o.parameter==0){if(armored)++spare;else armored=true;}
            else{unsigned kind=o.parameter==-5?1:0;++charges[kind];if(!charges[selected])selected=kind;}
            o.type=Removed;playEffect(8);
        }else if(o.type==Checkpoint && touch){
            int floor=int(y)-24;
            if(std::isfinite(landing(terrain,o.x,floor,terrain.height))){
                hero.spawnX=o.x;hero.spawnY=floor;o.type=ActiveCheckpoint;playEffect(8);
            }
        }else if((o.type==Exit||o.type==Finish) && std::abs(hero.x-o.x)<22 && std::abs(hero.y-y)<55)advance=stage<10;
        else if(hazard(o.type) && touch)damage(o.x);
        else if((o.type==Spring || o.type==64) && touch && hero.vy>=0){
            hero.springRise=true;hero.grounded=false;hero.vy=-11;hero.boost=0;playEffect(10);
        }else if(platform(o.type) && hero.vy>=0){
            double top=y+a->bounds.top;
            if(hero.x>=o.x+a->bounds.left && hero.x<=o.x+a->bounds.right && previousY<=top+1 && hero.y>=top){
                hero.y=top;hero.grounded=true;hero.vy=0;hero.boost=0;hero.pose=std::abs(hero.vx)>.2?1:0;support=int(&o-objects.data());
                if((o.type==26||o.type==27||o.type==45) && !o.timer)o.timer=sceneTick;


            }
        }
    }
    for(auto& effect:spawned){
        auto slot=std::find_if(objects.begin()+authoredObjects.size(),objects.end(),[](const Spawn& o){return o.type==Removed;});
        if(slot!=objects.end())*slot=effect;else objects.push_back(effect);
    }
    if(spinTicks && (--spinTicks==0 || hero.grounded))spinTicks=0;
    if(advance)loadStage(stage+1);
}
inline void loadActors(const lomax::Bytes& common){
    auto colors=lomax::stageColors(medieval);
    hench=lomax::stageActor(medieval,3,"YATS",colors);
    jumpingEnemy=lomax::stageActor(medieval,3,"PMUJ",colors);
    gate=lomax::stageActor(medieval,35,"TIXE",colors);
    decoration=lomax::stageActor(medieval,7,"ARAP",colors);



    art=lomax::stageActor(common,0,"1ATS",lomax::stageColors(common));
    art.clips[1]=lomax::stageActor(common,0," NUR",lomax::stageColors(common)).clips[0];
    art.clips[2]=lomax::stageActor(common,0,"1PMJ",lomax::stageColors(common)).clips[0];spinArt=lomax::stageActor(common,0,"NIPS",lomax::stageColors(common));
    auto commonColors=lomax::stageColors(common);
    auto sourceArt=[&](unsigned id,const char* seq){return lomax::stageActor(common,id,seq,commonColors);};
    missile=sourceArt(1,"SNIE");duckArt=sourceArt(0,"KCUD");walkArt=sourceArt(0,"KLAW");
    rollArt=sourceArt(0,"54UR");climbArt=sourceArt(0,"MILC");
    hurtArt=sourceArt(0,"HCUO");deathArt=sourceArt(0,"ONHO");
    font=sourceArt(22,"TESC");
    visuals[lomax::Freed]=sourceArt(4,"POLP");visuals[lomax::Pot]=sourceArt(3,"YALC");
    visuals[lomax::Pickup]=sourceArt(2,"MLEH");visuals[lomax::Bridge]=sourceArt(0,"2IUB");
    for(auto entry:std::map<unsigned,std::string>{{11,"1TOR"},{12,"TOOB"},{13,"FRUS"},{14,"FRUS"},{15,"KLAW"},{18,"ELOP"},{22,"LLAB"},{25,"EERT"},{32,"1VAW"},{36," NOT"},{41,"SNIE"},{42,"SNIE"},{43,"GNAH"},{45," XOB"},{46,"SNIE"},{51,"YATS"},{52,"YATS"},{53,"EERT"},{54,"EERT"},{59,"SSOB"},{60,"MOOB"},{61,"SNIE"},{64,"LLAB"},{66,"HCUO"},{24,"EPOR"},{17," DAP"},{34,"SNIE"},{49,"YATS"},{44,"HSIF"},{30,"YATS"},{29," SIV"},{37,"HCUO"},{38,"HCUO"},{39,"HCUO"},{56,"HCUO"},{57,"HCUO"},{58,"HCUO"},{23,"NIAM"},{47,"NIAM"},{48,"NIAM"},{26,"EERT"},{27,"EERT"},{28,"EERT"}})
        visuals[entry.first]=lomax::stageActor(medieval,entry.first,entry.second,colors);
    wizardLand=lomax::stageActor(medieval,30,"DNAL",colors);
    wizardTalk=lomax::stageActor(medieval,30,"KLAT",colors);
    visuals[50]=lomax::stageActor(medieval,50,"MIWS",colors);
    sharkBite=lomax::stageActor(medieval,50,"ETIB",colors);
    visuals[63]=lomax::stageActor(medieval,63," YLF",colors);
    thiefWalk=lomax::stageActor(medieval,49,"KLAW",colors);
    thiefGrab=lomax::stageActor(medieval,49,"BARG",colors);
    visuals[lomax::BalloonBomb]=lomax::stageActor(medieval,22,"BMOB",colors);
    visuals[lomax::AirMissile]=lomax::stageActor(medieval,59,"BMOB",colors);
    visuals[lomax::BossDive]=lomax::stageActor(medieval,59," GIB",colors);
    visuals[lomax::FishBubble]=lomax::stageActor(medieval,29," BUB",colors);
    visuals[lomax::FallenTree]=lomax::stageActor(medieval,25,"HCER",colors);
    visuals[lomax::Blast]=sourceArt(11,"SNIE");
    visuals[lomax::ActiveCheckpoint]=lomax::stageActor(medieval,34,"IEWZ",colors);
}
}
