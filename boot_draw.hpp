std::vector<lomax::BootFace> bootLogo;
void bootScreen(HDC dc,int w,int h,bool sony,int age){
    int size=std::min(h,w*3/4);
    auto pos=[&](double x,double y){return POINT{LONG(w*.5+x*size),LONG((h-size)*.5+y*size)};};
    double light=std::min(1.,(age+1)/18.);
    auto ink=[&](unsigned rgb){
        auto c=[&](unsigned n){return int(n*light+(sony?250:0)*(1-light));};
        return RGB(c(rgb>>16),c((rgb>>8)&255),c(rgb&255));
    };
    HGDIOBJ ob=SelectObject(dc,GetStockObject(DC_BRUSH)),op=SelectObject(dc,GetStockObject(DC_PEN));
    auto polygon=[&](POINT* pts,int count,unsigned rgb){
        auto color=ink(rgb);SetDCBrushColor(dc,color);SetDCPenColor(dc,color);Polygon(dc,pts,count);
    };
    RECT r{0,0,w,h};SetDCBrushColor(dc,sony?RGB(250,250,250):RGB(0,0,0));FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    if(sony){
        POINT left[]={pos(-.205,.39),pos(-.012,.20),pos(.035,.245),pos(-.06,.44),pos(-.016,.48),pos(-.087,.51)};
        POINT right[]={pos(.205,.39),pos(.012,.58),pos(-.035,.535),pos(.06,.34),pos(.016,.30),pos(.087,.27)};
        polygon(left,6,0xe88b22);polygon(right,6,0xd54c1c);
    }else{
        for(const auto& f:bootLogo){
            POINT pts[3];for(int j=0;j<3;++j)pts[j]=pos(f.x[j]*.00032,.485+f.y[j]*.00032);
            polygon(pts,3,f.color);
        }
    }
    auto line=[&](const wchar_t* text,double y,double height,bool bold){
        HFONT font=CreateFontW(-std::max(1,int(size*height)),0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,
                               DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,sony?L"Georgia":L"Segoe UI");
        auto old=SelectObject(dc,font);RECT box{0,pos(0,y).y,w,h};DrawTextW(dc,text,-1,&box,DT_CENTER|DT_TOP|DT_SINGLELINE);
        SelectObject(dc,old);DeleteObject(font);
    };
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,ink(sony?0x202020:0xffffff));
    if(sony){line(L"SONY",.59,.075,true);line(L"COMPUTER ENTERTAINMENT",.675,.027,false);}
    else{line(L"PlayStation",.64,.074,true);line(L"Licensed by Sony Computer Entertainment Europe",.79,.027,false);}
    SelectObject(dc,op);SelectObject(dc,ob);
}
