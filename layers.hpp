#pragma once
#include <d2d1.h>
#include <wrl/client.h>
#include "sprites.hpp"
#include <cmath>
#include <map>

struct Layers {
    template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
    Ptr<ID2D1Factory> factory;
    Ptr<ID2D1HwndRenderTarget> target;
    Ptr<ID2D1Bitmap> ground,trees,towers;
    std::map<const lomax::Piece*,Ptr<ID2D1Bitmap>> actors;
    Ptr<ID2D1Bitmap> bitmap(int w,int h,const std::vector<unsigned>& pixels){
        Ptr<ID2D1Bitmap> result;
        auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
        if(FAILED(target->CreateBitmap(D2D1::SizeU(w,h),pixels.data(),w*4,props,&result)))throw std::runtime_error("Error al crear una textura.");
        return result;
    }
    Ptr<ID2D1Bitmap> terrainBitmap(const lomax::Map& m){
        auto data=m.rgb;
        for(auto& p:data)p=p==0xff000000u?0:p|0xff000000u;
        return bitmap(m.width,m.height,data);
    }
    void prepare(HWND window,int w,int h,const lomax::Map& m,const lomax::Map& nearLayer,const lomax::Map& farLayer){
        if(!factory && FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())))throw std::runtime_error("Direct2D no disponible.");
        if(target){
            auto s=target->GetPixelSize();
            if(s.width==unsigned(w)&&s.height==unsigned(h))return;
            if(SUCCEEDED(target->Resize(D2D1::SizeU(w,h))))return;
            discard();
        }
        auto props=D2D1::RenderTargetProperties();props.dpiX=props.dpiY=96;
        if(FAILED(factory->CreateHwndRenderTarget(props,D2D1::HwndRenderTargetProperties(window,D2D1::SizeU(w,h)),&target)))throw std::runtime_error("No se pudo iniciar el renderizado.");
        ground=terrainBitmap(m);trees=terrainBitmap(nearLayer);towers=terrainBitmap(farLayer);
    }
    void discard(){actors.clear();ground.Reset();trees.Reset();towers.Reset();target.Reset();}
    void tile(ID2D1Bitmap* img,float cameraX,float cameraY,float vw){
        auto s=img->GetSize();
        for(float x=-std::fmod(cameraX,s.width);x<vw;x+=s.width)
            target->DrawBitmap(img,D2D1::RectF(x,-cameraY,x+s.width,s.height-cameraY),1,D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    }
    void sprite(const lomax::Piece& p,const lomax::Art& art){
        auto& image=actors[&p];
        if(!image){std::vector<unsigned> data;data.reserve(p.pixels.size());
            for(auto i:p.pixels)data.push_back(i?0xff000000u|art.colors[i]:0);
            image=bitmap(p.w,p.h,data);
        }
        target->DrawBitmap(image.Get(),D2D1::RectF(float(p.x),float(p.y),float(p.x+p.w),float(p.y+p.h)),1,D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    }
};
