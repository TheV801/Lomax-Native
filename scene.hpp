#pragma once
#include "sprites.hpp"
#include "motion.hpp"
namespace lomax {
struct Spawn{unsigned type;int x,y;int parameter=0;unsigned timer=0;
    int homeX=x,homeY=y;
    std::array<int,5> args{};
    int dx=0,dy=0;int climbTop=y;};
inline std::vector<Spawn> placements(const Bytes& world,unsigned layer){
    for(size_t i=0;i+8<=world.size();){
        unsigned n=be32(&world[i+4]),tag=be32(&world[i]);i+=8;
        if(n>world.size()-i)break;
        if(tag==0x474e4d59 && layer--==0){
            std::vector<Spawn> result;
            for(size_t pos=i;pos+10<=i+n;){
                auto len=le16(&world[pos]);
                if(len<10||len>i+n-pos)throw std::runtime_error("Objeto de mapa incompleto.");
                result.push_back({le16(&world[pos+2]),int(le16(&world[pos+4])),int(le16(&world[pos+6])),len>=12?int(std::int16_t(le16(&world[pos+10]))):0});
                auto& actor=result.back();
                for(size_t j=0;j<actor.args.size() && 12+2*j<=len;++j)
                    actor.args[j]=std::int16_t(le16(&world[pos+10+2*j]));
                pos+=len;
            }
            return result;
        }
        i+=n;
    }
    throw std::runtime_error("Faltan los objetos del mapa.");
}
// Decode authored actor poses, including packed 4-bit frames.
inline Art stageActor(const Bytes& world,unsigned actor,const std::string& sequence,const Bytes& colors){
    std::map<unsigned,Bytes> banks;
    Bytes script;
    for(size_t i=0;i+8<=world.size();){
        unsigned n=be32(&world[i+4]),tag=be32(&world[i]);i+=8;
        if(n>world.size()-i)throw std::runtime_error("Bloque de actor incompleto.");
        if(tag==0x414e494d && n>=12)banks[le16(&world[i+8])+1]=Bytes(world.begin()+i,world.begin()+i+n);
        if(tag==0x4e4d5920)script.assign(world.begin()+i,world.begin()+i+n);
        i+=n;
    }
    Art out{};
    size_t pos=0;
    for(unsigned id=0;pos+2<=script.size();++id){
        size_t namesize=le16(&script[pos]);pos+=2+namesize;
        if(pos+6>script.size())break;
        unsigned count=le16(&script[pos+2]);pos+=6;
        for(unsigned j=0;j<count;++j){
            if(pos+8>script.size())throw std::runtime_error("Secuencia incompleta.");
            std::string name(script.begin()+pos,script.begin()+pos+4);
            unsigned len=le16(&script[pos+4]);pos+=8;
            if(len>script.size()-pos)throw std::runtime_error("Longitud de secuencia incorrecta.");
            if(id==actor && name==sequence){
                if(len<20)throw std::runtime_error("Secuencia sin cabecera.");
                auto edge=[&](size_t offset){return int(std::int16_t(le16(&script[pos+offset])));};
                out.bounds={edge(4),edge(6),edge(8),edge(10)};
                Pose pose;
                for(size_t r=pos+20;r+8<=pos+len;r+=8){
                    unsigned frame=script[r+1];
                    if(!frame||!banks.count(script[r])){
                        if((script[r+6]&128) && !pose.empty()){out.clips[0].push_back(std::move(pose));pose={};}
                        continue;
                    }
                    const auto& b=banks.at(script[r]);unsigned fmt=le16(&b[6]);
                    if(frame>le16(&b[4]))throw std::runtime_error("Fotograma ausente.");
                    size_t at=12;bool packed=fmt&0x8000;
                    for(unsigned f=1;f<=frame;++f){
                        if(at+8>b.size())throw std::runtime_error("Actor truncado.");
                        int w=le16(&b[at]),h=le16(&b[at+2]);
                        size_t stride=packed?(w+1)/2:w,bytes=stride*h;
                        if(bytes>b.size()-at-8)throw std::runtime_error("Sprite de mapa truncado.");
                        if(f==frame){
                            // Pose coordinates already place the cropped image. The bank's
                            // crop origin belongs to its source canvas, not the world.
                            Piece p{int(std::int16_t(le16(&script[r+2]))),
                                int(std::int16_t(le16(&script[r+4]))),w,h,Bytes(size_t(w)*h)};
                            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                                auto raw=b[at+8+y*stride+(packed?x/2:x)];
                                p.pixels[y*w+x]=packed?((raw>>(4*(x%2)))&15):raw;
                            }
                            unsigned pal=script[r+7];
                            for(unsigned k=0;k<(packed?16u:256u);++k){
                                size_t off=8+pal*512+2*k;
                                if(off+2>colors.size())throw std::runtime_error("Paleta de actor ausente.");
                                auto c=le16(&colors[off]);
                                p.colors[k]=rgb555(c);
                            }
                            p.helmetLayer=(script[r+6]&1)!=0;
                            orient(p,script[r+6]);
                            pose.push_back(std::move(p));
                        }
                        at=(at+8+bytes+3)&~size_t(3);
                    }
                    if(script[r+6]&128){out.clips[0].push_back(std::move(pose));pose={};}
                }
                if(out.clips[0].empty())throw std::runtime_error("Secuencia sin imagenes.");
                for(auto& frame:out.clips[0])std::reverse(frame.begin(),frame.end());
                return out;
            }
            pos+=len;
        }
    }
    throw std::runtime_error("Actor ausente.");
}
}
