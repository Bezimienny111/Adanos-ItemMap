#pragma once

#include "Hud.h"

namespace adanos {
struct MapHover {
    int slot=-1, distance=INT_MAX, x{},y{}, more{};
    Vec3 position{};
    std::vector<std::pair<std::wstring,int>> names;

    void consider(const Controls& ui,int cell,bool first,int px,int py,int radius,
                  const Marker& item,const Scenery& scene) {
        if (first) {
            int dx=ui.mouseX-px,dy=ui.mouseY-py;
            if (std::abs(dx)>radius || std::abs(dy)>radius) return;
            int d=dx*dx+dy*dy;
            if (d>=distance) return;
            slot=cell;
            distance=d;
            x=px;
            y=py;
            position=item.position;
            more=0;
            names.clear();
        }
        if (slot!=cell) return;
        auto title=item.title(scene);
        if (item.lock==KeyChest) title+=L" (klucz)";
        if (item.lock>=LockI && item.lock<=LockIII) {
            title+=L" (zamek ";
            title+=std::wstring(int(item.lock)-int(LockI)+1,L'I');
            title+=item.keyAlternative ? L" lub klucz)" : L")";
        }
        if (item.empty && isChest(item.category)) title+=L" (bez łupu)";
        if (item.used) title+=L" (użyte)";
        for (auto& [name,count]:names) {
            if (name==title) {
                ++count;
                return;
            }
        }
        if (names.size()<5) names.emplace_back(std::move(title),1);
        else ++more;
    }
};

inline void directionArrow(Gdiplus::Graphics& g,int x,int y,float dx,float dy,Gdiplus::Color color) {
    using namespace Gdiplus;
    float length=std::hypot(dx,dy);
    if (!(length>.001f)) return;
    dx/=length;
    dy/=length;
    PointF shape[]={{x+14*dx,y+14*dy},{x-9*dx+8*dy,y-9*dy-8*dx},
                    {x-5*dx,y-5*dy},{x-9*dx-8*dy,y-9*dy+8*dx}};
    Pen edge(Color(255,24,17,11),3);
    SolidBrush fill(color);
    g.DrawPolygon(&edge,shape,4);
    g.FillPolygon(&fill,shape,4);
}

void Panels::map(Gdiplus::Graphics& g,int width,int height,Controls& ui,const Reader& world,
         const Camera& camera,Atlas& atlas,const Options& options,const Scenery& scene) {
    using namespace Gdiplus;
    auto hero=onMap(world.player ? *world.player : camera.eye());
    ui.map=MapLayout(width,height,hero,ui.filter);
    const auto& layout=ui.map;
    int size=layout.size,x=layout.x,y=layout.y,legend=layout.legend;
    if (size<300) return;
    panel(g,x-12,y-12,size+292,size+24);
    float half=.5f/ui.zoom;
    auto [u,v]=ui.center();
    int span=size*ui.zoom;
    int left=x-int((u-half)*span),top=y-int((v-half)*span);
    GraphicsState clip=g.Save();
    g.SetClip(Rect(x,y,size,size));
    const bool allIcons=options[Images] && (ui.zoom>=4 || (ui.filter>=RichChest && ui.filter<=KeyChest) ||
        ui.filter==Teleport || ui.filter==Egg);
    const int side=int(options[Size])+4;
    const MapKey key{&world,world.itemRevision,size,span,left-x,top-y,ui.filter,side,
                     options[Images]!=0,options[EmptyChests]!=0,options[UsedWheels]!=0};
    const bool rebuild=key!=cached;
    if (rebuild) mapPixels.resize(size_t(size)*size);
    Bitmap surface(size,size,size*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(mapPixels.data()));
    if (rebuild) {
        Graphics background(&surface);
        background.Clear(Color(255,17,26,32));
        hasMap=atlas.draw(background,"g3_map_world",Rect(left-x,top-y,span,span));
    }
    MapHover hover;
    int hoverRadius=0;
    if (ui.request) ui.mouseMove(ui.request->x,ui.request->y);
    bool picking=!ui.dragging && layout.inside(ui.mouseX,ui.mouseY);
    int total=0,inView=0;
    // Icons sit above ordinary dots and take priority for both hover and right-click.
    for (bool icons:{false,true}) {
        if (icons ? !key.images : allIcons) continue;
        const int radius=icons ? side/2 : std::clamp(side/7,3,6);
        const int pitch=2*radius+2;
        const int cells=size/pitch+1;
        std::vector<bool> occupied(size_t(cells)*cells);
        MapHover layerHover;
        std::unique_ptr<Graphics> painter;
        if (rebuild && icons) painter=std::make_unique<Graphics>(&surface);
        for (const auto& item:world.items) {
            const bool special=item.category==RarePlant || item.category==BoostPotion ||
                item.category==Tablet || item.category==Bookstand;
            if ((allIcons || (key.images && special))!=icons) continue;
            if ((item.empty && key.hideEmpty) || (item.used && key.hideUsed) || !item.onPage(ui.filter)) continue;
            auto p=onMap(item.position);
            if (!(p.u>=0 && p.u<1 && p.v>=0 && p.v<1)) continue;
            ++total;
            int px=left+int(p.u*span), py=top+int(p.v*span);
            if (px<x || px>=x+size || py<y || py>=y+size) continue;
            ++inView;
            int slot=((py-y)/pitch)*cells+(px-x)/pitch;
            if (picking) layerHover.consider(ui,slot,!occupied[slot],px,py,radius+2,item,scene);
            if ((!picking && !rebuild) || occupied[slot]) continue;
            occupied[slot]=true;
            if (!rebuild) continue;
            const auto c=styles[item.category].color;
            if (!icons) {
                dot(px-x,py-y,radius,c,size);
                continue;
            }
            Rect target(px-x-radius,py-y-radius,side,side);
            if (atlas.draw(*painter,item.icon,target)) {
                if (isChest(item.category)) chestFrame(*painter,item.category,px-x,py-y,side,255);
                continue;
            }
            if (item.category==BoostPotion && atlas.draw(*painter,"it_potion_hpmax",target)) continue;
            if (item.category==RarePlant && atlas.draw(*painter,"it_plant_perm_01",target)) continue;
            SolidBrush ink(Color(255,GetRValue(c),GetGValue(c),GetBValue(c)));
            Pen outline(Color(235,24,20,16));
            Rect mark(px-x-5,py-y-5,11,11);
            painter->FillEllipse(&ink,mark);
            painter->DrawEllipse(&outline,mark);
        }
        if (layerHover.slot>=0) {
            hover=std::move(layerHover);
            hoverRadius=radius;
        }
    }
    cached=key;
    g.DrawImage(&surface,x,y,size,size);
    if (ui.request && picking) {
        if (hover.slot>=0) ui.target=Waypoint{hover.position,hover.names.front().first,true};
        else {
            MapPoint pick{float(ui.mouseX-left)/span,float(ui.mouseY-top)/span};
            Vec3 point=fromMap(pick);
            point.y=scene.ground(point).value_or(world.player.value_or(Vec3{}).y);
            ui.target=Waypoint{point,L"Cel podróży"};
        }
    }
    ui.request.reset();
    if (ui.target) {
        auto p=onMap(ui.target->point);
        int tx=left+int(p.u*span), ty=top+int(p.v*span);
        Pen edge(Color(255,26,17,10),5), ink(gold,2);
        for (auto pen:{&edge,&ink}) {
            g.DrawEllipse(pen,tx-11,ty-11,22,22);
            g.DrawLine(pen,tx-16,ty,tx+16,ty);
            g.DrawLine(pen,tx,ty-16,tx,ty+16);
        }
    }
    int hx=left+int(hero.u*span),hy=top+int(hero.v*span);
    SolidBrush spot(Color(255,203,39,39));
    Pen ring(Color(255,255,255,244),2);
    g.FillEllipse(&spot,hx-6,hy-6,12,12);
    g.DrawEllipse(&ring,hx-6,hy-6,12,12);
    if (camera.valid()) ui.heading=camera.axis(3);
    directionArrow(g,hx,hy,ui.heading.x,-ui.heading.z,Color(255,246,64,43));
    if (hover.slot>=0) {
        Pen highlight(gold,2);
        int ringRadius=hoverRadius+4;
        g.DrawEllipse(&highlight,hover.x-ringRadius,hover.y-ringRadius,2*ringRadius,2*ringRadius);
    }
    g.Restore(clip);
    line(g,legend,y+6,heading,gold,L"ItemMapa");
    pageButtons(g,layout,legend+134,y+5);
    line(g,legend,y+41,caption,muted,L"W kadrze "+std::to_wstring(inView)+L" / "+std::to_wstring(total)
         +L"     ×"+std::to_wstring(ui.zoom));
    line(g,legend,y+62,caption,gold,world.player?L"Czerwony znacznik   Bohater":L"Czerwony znacznik   Kamera");
    int hot=layout.categoryAt(ui.mouseX,ui.mouseY);
    for (int i=layout.start;i<layout.end;++i) {
        int row=layout.row(i);
        SolidBrush fill(i==ui.filter ? Color(255,87,72,45) :
                        i==hot && !ui.dragging ? Color(255,53,64,69) : Color(255,26,34,40));
        g.FillRectangle(&fill,legend,row,246,layout.gap-1);
        if (i>=0) {
            auto c=styles[i].color;
            SolidBrush ink(Color(255,GetRValue(c),GetGValue(c),GetBValue(c)));
            g.FillEllipse(&ink,legend+10,row+layout.gap/2-4,8,8);
        }
        line(g,legend+26,row+(layout.gap-22)/2,body,i==ui.filter?gold:text,
             i==Important ? L"Najważniejsze" : i==Bonuses ? L"Premie do statystyk" :
             i==AllItems ? L"Wszystkie kategorie" : i==Plant ? L"Wszystkie rośliny" :
             i==Potion ? L"Wszystkie mikstury" : styles[i].name);
    }
    if (!hasMap) line(g,x+10,y+8,caption,gold,L"Brak podkładu mapy");
    if (layout.row(layout.end)<=y+size-146) {
        line(g,legend,y+size-140,caption,text,L"Kliknij kategorię lub użyj [  ]");
        line(g,legend,y+size-118,caption,text,L"Kółko lub −  =    Zbliżenie");
        line(g,legend,y+size-96,caption,text,L"Przeciągnij LPM, aby przesunąć");
        line(g,legend,y+size-74,caption,text,L"Najedź na znacznik, aby poznać nazwę");
    }
    line(g,legend,y+size-43,caption,text,L"PPM   Ustaw cel     Del   Usuń cel");
    line(g,legend,y+size-21,caption,gold,std::wstring(ui.pauseLabel())+L"    Esc   Zamknij");
    if (hover.slot<0) return;
    if (hover.more) hover.names.emplace_back(L"+ "+std::to_wstring(hover.more)+L" kolejnych",1);
    int w=100,h=16+22*int(hover.names.size());
    for (auto& [name,count]:hover.names) {
        if (count>1) name+=L"  ×"+std::to_wstring(count);
        RectF bounds;
        g.MeasureString(name.c_str(),-1,&body,PointF(),&bounds);
        w=std::max(w,int(bounds.Width)+25);
    }
    w=std::min(w,size-8);
    int tx=ui.mouseX+18+w<x+size ? ui.mouseX+18 : std::max(x+4,ui.mouseX-18-w);
    int ty=ui.mouseY+18+h<y+size ? ui.mouseY+18 : std::max(y+4,ui.mouseY-18-h);
    panel(g,tx,ty,w,h);
    clip=g.Save();
    g.SetClip(Rect(tx+4,ty+4,w-8,h-8));
    int i=0;
    for (const auto& entry:hover.names)
        line(g,tx+10,ty+7+22*i++,body,text,entry.first);
    g.Restore(clip);
}

inline const wchar_t* offscreenDirection(const Camera& camera,Vec3 delta) {
    const auto right=camera.axis(0),forward=camera.axis(3);
    float dx=(right.x*delta.x+right.z*delta.z)/std::max(.001f,std::hypot(right.x,right.z));
    float dz=(forward.x*delta.x+forward.z*delta.z)/std::max(.001f,std::hypot(forward.x,forward.z));
    if (std::abs(dx)>.35f*std::abs(dz)) return dx<0 ? L"W lewo" : L"W prawo";
    return dz<0 ? L"Za Tobą" : L"Przed Tobą";
}

RECT Hud::waypoint(Gdiplus::Graphics& g,const Camera& camera,Vec3 hero,const Waypoint& target) {
    using namespace Gdiplus;
    int x=0,y=0;
    bool visible=camera.project(target.point,width,height,x,y)
                 && x>=20 && x<width-20 && y>=38 && y<height-8;
    if (!visible) {
        x=width/2;
        y=height*4/5;
    }
    const Color gold(255,255,207,96);
    const int cy=visible ? y+(y<68 ? 25 : -52) : y;
    SolidBrush plaque(Color(215,22,19,15));
    wchar_t distance[32];
    float metres=target.distance(hero);
    if (metres>=1000) swprintf_s(distance,L"%.2f km",metres/1000);
    else swprintf_s(distance,L"%.0f m",metres);
    std::wstring caption;
    if (!visible || target.object) {
        caption=visible ? target.name : offscreenDirection(camera,target.point-hero);
        if (caption.size()>21) caption=caption.substr(0,20)+L"…";
        caption+=L"   ";
    }
    caption+=distance;
    const int half=!visible ? 96 : target.object ? 124 : 48;
    const int cx=std::clamp(x,half+8,width-half-8);
    g.FillRectangle(&plaque,cx-half,cy-12,half*2,24);
    label(g,labels,cx,cy,RGB(255,222,144),caption.c_str(),255);
    const auto saved=g.Save();
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    if (visible) {
        Pen edge(Color(245,30,19,10),4),ring(gold,2);
        SolidBrush fill(Color(210,87,56,19));
        Point pin[]={{x,y-33},{x+8,y-23},{x,y-6},{x-8,y-23}};
        g.DrawEllipse(&edge,x-15,y-4,30,8);
        g.DrawEllipse(&ring,x-15,y-4,30,8);
        g.FillPolygon(&fill,pin,4);
        g.DrawPolygon(&edge,pin,4);
        g.DrawPolygon(&ring,pin,4);
    }
    g.Restore(saved);
    return {std::min(x-20,cx-half-30),std::min(y-38,cy-16),
            std::max(x+20,cx+half+30),std::max(y+8,cy+16)};
}
void Hud::drawMap(Frame& frame) {
    auto& [hud,g,world,options,camera,current,count]=frame;
    if (ui.panel==Panel::Map) {
        const auto& config=ui.mapOptionsFile ? *ui.mapOptionsFile : options;
        panels.map(g,width,height,ui,world,*camera,atlas,config,scenery);
        return;
    }
    if (ui.target && width>=320 && height>=160 && ui.panel==Panel::None) {
        auto bounds=waypoint(g,*camera,world.player.value_or(camera->eye()),*ui.target);
        UnionRect(&current,&current,&bounds);
    }
}
} // namespace adanos
