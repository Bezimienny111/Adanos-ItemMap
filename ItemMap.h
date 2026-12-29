// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Hud.h"
#include "GoldenTrail.h"

namespace adanos {
// Secondary objectives stay small. Only the nearest gets a distance, edge arrow and trail.
inline void questDiamond(Gdiplus::Graphics& g,int x,int y,int radius) {
    using namespace Gdiplus;
    Point points[]={{x,y-radius},{x+radius,y},{x,y+radius},{x-radius,y}};
    SolidBrush fill(Color(235,255,207,96));
    Pen edge(Color(245,39,24,10),2);
    g.FillPolygon(&fill,points,4);
    g.DrawPolygon(&edge,points,4);
}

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
        auto title=item.mapTitle(scene);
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

struct MapArea {
    float west=mapWest,north=mapNorth,metres=mapWidth;

    MapPoint project(Vec3 p) const { return {(p.x-west)/metres,(north-p.z)/metres}; }
    Vec3 point(MapPoint p) const { return {west+p.u*metres,0,north-p.v*metres}; }

    static MapArea fit(const Reader& world,Vec3 hero) {
        float left=hero.x,right=hero.x,bottom=hero.z,top=hero.z;
        // Keep the same scale when changing categories.
        for (const auto& item:world.items) {
            if (!item.onPage(AllItems)) continue;
            left=std::min(left,item.position.x);
            right=std::max(right,item.position.x);
            bottom=std::min(bottom,item.position.z);
            top=std::max(top,item.position.z);
        }
        float side=std::max(100.f,1.12f*std::max(right-left,top-bottom));
        return {(left+right-side)*.5f,(bottom+top+side)*.5f,side};
    }

    int step(int span) const {
        int spacing=1;
        while (spacing*span<metres*72) spacing*=2;
        return spacing;
    }

    void grid(Gdiplus::Graphics& g,int x,int y,int span,int size) const {
        Gdiplus::Pen minor(Gdiplus::Color(255,43,61,69)),major(Gdiplus::Color(255,67,86,92));
        float scale=span/metres;
        int spacing=step(span);
        auto axis=[&](float origin,bool vertical) {
            int first=int(std::ceil(-origin/(spacing*scale)));
            for (int i=first;;++i) {
                int pixel=int(std::round(origin+i*spacing*scale));
                if (pixel>=size) break;
                auto* pen=i%4 ? &minor : &major;
                if (vertical) g.DrawLine(pen,pixel,0,pixel,size);
                else g.DrawLine(pen,0,pixel,size,pixel);
            }
        };
        axis(x-west*scale,true);
        axis(y+north*scale,false);
    }
};

inline constexpr Localized layerNames[]{
    {L"Aktywne zadania",L"Active quests"},{L"Przedmioty misyjne",L"Mission items"},
    {L"Bossowie i smoki",L"Bosses and dragons"},
    {L"Złoża",L"Ore veins"},{L"Pirackie skarby",L"Pirate treasures"}
};
inline constexpr COLORREF layerColors[]{RGB(79,222,255),RGB(140,239,124),RGB(255,87,68),RGB(200,158,255),RGB(255,197,54)};

void Panels::map(Gdiplus::Graphics& g,int width,int height,Controls& ui,const Reader& world,
         const Camera& camera,Atlas& atlas,const Options& options,const Scenery& scene) {
    using namespace Gdiplus;
    auto position=world.player.value_or(camera.eye());
    auto standard=onMap(position);
    bool useImage=standard.u>=0 && standard.u<1 && standard.v>=0 && standard.v<1 && atlas.image("g3_map_world");
    auto area=useImage ? MapArea{} : MapArea::fit(world,position);
    auto hero=area.project(position);
    bool boundsChanged=useImage!=hasMap || (!useImage && (hero.u!=ui.map.hero.u || hero.v!=ui.map.hero.v));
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
    const int side=int(options[mapDisplay ? MapIconSize : Size])+4;
    const MapKey key{&world,world.itemRevision,size,span,left-x,top-y,ui.filter,side,
                     options[Images]!=0,options[EmptyChests]!=0,options[UsedWheels]!=0};
    const bool rebuild=boundsChanged || key!=cached;
    if (rebuild) mapPixels.resize(size_t(size)*size);
    Bitmap surface(size,size,size*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(mapPixels.data()));
    if (rebuild) {
        Graphics background(&surface);
        background.Clear(Color(255,17,26,32));
        hasMap=useImage && atlas.draw(background,"g3_map_world",Rect(left-x,top-y,span,span));
        if (!hasMap) area.grid(background,left-x,top-y,span,size);
    }
    MapHover hover;
    int hoverRadius=0;
    if (ui.request) ui.mouseMove(ui.request->x,ui.request->y);
    bool picking=!ui.dragging && layout.inside(ui.mouseX,ui.mouseY);
    int total=0,inView=0;
    // Icons sit above ordinary dots and take priority for both hover and right-click.
    for (bool icons:{false,true}) {
        if (icons ? !key.images : allIcons) continue;
        const int radius=icons ? side/2 : std::max(2,(side+3)/7);
        const int pitch=2*radius+2;
        const int cells=size/pitch+1;
        std::vector<bool> occupied;
        if (rebuild || picking) occupied.resize(size_t(cells)*cells);
        MapHover layerHover;
        std::unique_ptr<Graphics> painter;
        if (rebuild && icons) painter=std::make_unique<Graphics>(&surface);
        for (const auto& item:world.items) {
            const auto flags=mapLayers ? item.layers : 0;
            const bool special=flags || item.category==RarePlant || item.category==BoostPotion ||
                item.category==Tablet || item.category==Bookstand;
            if ((allIcons || (key.images && special))!=icons) continue;
            if ((item.empty && key.hideEmpty) || (item.used && key.hideUsed) || !item.onPage(ui.filter)) continue;
            auto p=area.project(item.position);
            if (!(p.u>=0 && p.u<1 && p.v>=0 && p.v<1)) continue;
            ++total;
            int px=left+int(p.u*span), py=top+int(p.v*span);
            if (px<x || px>=x+size || py<y || py>=y+size) continue;
            ++inView;
            if (!rebuild) {
                if (!picking) continue;
                // Only cells touching the pointer can participate in a hover.
                if (std::abs(px-ui.mouseX)>pitch+radius+2 || std::abs(py-ui.mouseY)>pitch+radius+2) continue;
            }
            int slot=((py-y)/pitch)*cells+(px-x)/pitch;
            if (picking) layerHover.consider(ui,slot,!occupied[slot],px,py,radius+2,item,scene);
            if ((!picking && !rebuild) || occupied[slot]) continue;
            occupied[slot]=true;
            if (!rebuild) continue;
            const int layer=ui.filter>=QuestLayer && ui.filter<=TreasureLayer ? ui.filter-QuestLayer :
                flags&Objective ? 0 : flags&Mission ? 1 : flags&Boss ? 2 : flags&Ore ? 3 : 4;
            const auto c=flags ? layerColors[layer] : styles[item.category].color;
            if (!icons) {
                dot(px-x,py-y,radius,c,size);
                continue;
            }
            Rect target(px-x-radius,py-y-radius,side,side);
            if (atlas.draw(*painter,item.icon,target)) continue;
            if (item.category==BoostPotion && atlas.draw(*painter,"it_potion_hpmax",target)) continue;
            if (item.category==RarePlant && atlas.draw(*painter,"it_plant_perm_01",target)) continue;
            SolidBrush ink(Color(255,GetRValue(c),GetGValue(c),GetBValue(c)));
            Pen outline(Color(235,24,20,16));
            const int r=std::max(3,side/5);
            Rect mark(px-x-r,py-y-r,2*r+1,2*r+1);
            painter->FillEllipse(&ink,mark);
            painter->DrawEllipse(&outline,mark);
        }
        if (layerHover.slot>=0) {
            hover=std::move(layerHover);
            hoverRadius=radius;
        }
    }
    cached=key;
    auto mode=g.GetCompositingMode();
    g.SetCompositingMode(CompositingModeSourceCopy);
    g.DrawImage(&surface,x,y,size,size);
    g.SetCompositingMode(mode);
    if (ui.request && picking) {
        if (hover.slot>=0) ui.target=Waypoint{hover.position,hover.names.front().first,true};
        else {
            MapPoint pick{float(ui.mouseX-left)/span,float(ui.mouseY-top)/span};
            Vec3 point=area.point(pick);
            point.y=position.y; // Core resolves the terrain after the map consumes the click.
            ui.target=Waypoint{point,tr(L"Cel podróży",L"Destination")};
        }
    }
    ui.request.reset();
    if (ui.target) {
        if (questPins) for (size_t i=0;i<questPins->count;++i) {
            auto pin=area.project(questPins->points[i]);
            int px=left+int(pin.u*span), py=top+int(pin.v*span);
            if (layout.inside(px,py)) questDiamond(g,px,py,7);
        }
        auto p=area.project(ui.target->point);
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
    line(g,legend,y+6,heading,gold,tr(L"ItemMapa",L"ItemMap"));
    pageButtons(g,layout,legend+134,y+5);
    line(g,legend,y+41,caption,muted,tr(L"W kadrze ",L"In view ")+std::to_wstring(inView)+L" / "+std::to_wstring(total)
         +L"     ×"+std::to_wstring(ui.zoom));
    line(g,legend,y+62,caption,gold,world.player?tr(L"Czerwony znacznik   Bohater",L"Red marker   Hero"):tr(L"Czerwony znacznik   Kamera",L"Red marker   Camera"));
    int hot=layout.categoryAt(ui.mouseX,ui.mouseY);
    for (int i=layout.start;i<layout.end;++i) {
        int row=layout.row(i);
        SolidBrush fill(i==ui.filter ? Color(255,87,72,45) :
                        i==hot && !ui.dragging ? Color(255,53,64,69) : Color(255,26,34,40));
        g.FillRectangle(&fill,legend,row,246,layout.gap-1);
        if (i>=0 || i<Important) {
            auto c=i<Important ? layerColors[i-QuestLayer] : styles[i].color;
            SolidBrush ink(Color(255,GetRValue(c),GetGValue(c),GetBValue(c)));
            g.FillEllipse(&ink,legend+10,row+layout.gap/2-4,8,8);
        }
        line(g,legend+26,row+(layout.gap-22)/2,body,i==ui.filter?gold:text,
             i<Important ? layerNames[i-QuestLayer].get() :
             i==Important ? tr(L"Najważniejsze",L"Highlights") : i==Bonuses ? tr(L"Premie do statystyk",L"Stat bonuses") :
             i==AllItems ? tr(L"Wszystkie kategorie",L"All categories") : i==Plant ? tr(L"Wszystkie rośliny",L"All plants") :
             i==Potion ? tr(L"Wszystkie mikstury",L"All potions") : styles[i].name.get());
    }
    if (!hasMap) line(g,x+10,y+8,caption,gold,tr(L"Siatka   ",L"Grid   ")+std::to_wstring(area.step(span))+tr(L" m   ·   Północ ↑",L" m   ·   North ↑"));
    if (layout.row(layout.end)<=y+size-146) {
        line(g,legend,y+size-140,caption,text,tr(L"Kliknij kategorię lub użyj [  ]",L"Click a category or use [  ]"));
        line(g,legend,y+size-118,caption,text,tr(L"Kółko lub −  =    Zbliżenie",L"Wheel or −  =    Zoom"));
        line(g,legend,y+size-96,caption,text,tr(L"Przeciągnij LPM, aby przesunąć",L"Left-drag to pan"));
        line(g,legend,y+size-74,caption,text,tr(L"Najedź na znacznik, aby poznać nazwę",L"Hover over a marker for its name"));
    }
    line(g,legend,y+size-43,caption,text,tr(L"PPM   Ustaw cel     Del   Usuń cel",L"Right-click   Set target    Del   Clear"));
    line(g,legend,y+size-21,caption,gold,std::wstring(ui.pauseLabel())+tr(L"    Esc   Zamknij",L"    Esc   Close"));
    if (hover.slot<0) return;
    if (hover.more) hover.names.emplace_back(L"+ "+std::to_wstring(hover.more)+tr(L" kolejnych",L" more"),1);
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

struct EdgeArrow {
    int x,y;
    float dx,dy;
};

inline EdgeArrow edgeArrow(const Camera& camera,Vec3 delta,int width,int height) {
    // Follow the bearing on the ground even when the camera looks up or down.
    const auto right=camera.axis(0),forward=camera.axis(3);
    float dx=(right.x*delta.x+right.z*delta.z)/std::max(.001f,std::hypot(right.x,right.z));
    float dy=-(forward.x*delta.x+forward.z*delta.z)/std::max(.001f,std::hypot(forward.x,forward.z));
    const float length=std::hypot(dx,dy);
    if (length>.001f) {
        dx/=length;
        dy/=length;
    } else {
        dx=0;
        dy=-1;
    }
    // The top-left counters and the bottom XP / quick slots need clear space.
    const int side=std::clamp(height/40,24,44);
    const int top=std::min(78,height/4);
    const int bottom=height-std::min(height/4,height/6+12);
    const float scale=1.f/std::max(std::abs(dx),std::abs(dy));
    int x=width/2+int(std::round(dx*scale*(width/2-side)));
    int y=height/2+int(std::round(dy*scale*(dy<0 ? height/2-top : bottom-height/2)));
    return {x,y,dx,dy};
}

RECT Hud::waypoint(Gdiplus::Graphics& g,const Camera& camera,Vec3 hero,const Waypoint& target) {
    using namespace Gdiplus;
    int x=0,y=0;
    bool visible=camera.project(target.point,width,height,x,y)
                 && x>=20 && x<width-20 && y>=38 && y<height-8;
    const Color gold(255,255,207,96);
    SolidBrush plaque(Color(215,22,19,15));
    wchar_t distance[48];
    float metres=target.distance(hero);
    if (metres>=1000) swprintf_s(distance,L"%.2f km",metres/1000);
    else swprintf_s(distance,L"%.0f m",metres);
    const bool noRoute=trail::active && trail::active->guide.unavailable() && metres>4.f;
    if (noRoute) wcscat_s(distance,tr(L" · brak trasy",L" · no route"));
    if (!visible) {
        const auto arrow=edgeArrow(camera,target.point-hero,width,height);
        const int half=noRoute ? 80 : metres>=1000 ? 38 : 32;
        const int cx=std::clamp(arrow.x-int(std::round((half+44)*arrow.dx)),half+8,width-half-8);
        const int cy=arrow.y-int(std::round(48*arrow.dy));
        g.FillRectangle(&plaque,cx-half,cy-12,half*2,24);
        label(g,labels,cx,cy,RGB(255,222,144),distance,255);
        const auto saved=g.Save();
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        directionArrow(g,arrow.x,arrow.y,arrow.dx,arrow.dy,gold);
        g.Restore(saved);
        return {std::min(arrow.x-20,cx-half-4),std::min(arrow.y-20,cy-16),
                std::max(arrow.x+20,cx+half+4),std::max(arrow.y+20,cy+16)};
    }
    const int cy=y+(y<68 ? 25 : -52);
    std::wstring caption;
    if (target.object) {
        caption=target.name;
        if (caption.size()>21) caption=caption.substr(0,20)+L"…";
        caption+=L"   ";
    }
    caption+=distance;
    const int half=std::min(width/2-8,(target.object ? 124 : 48)+(noRoute ? 44 : 0));
    const int cx=std::clamp(x,half+8,width-half-8);
    g.FillRectangle(&plaque,cx-half,cy-12,half*2,24);
    label(g,labels,cx,cy,RGB(255,222,144),caption.c_str(),255);
    const auto saved=g.Save();
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    Pen edge(Color(245,30,19,10),4),ring(gold,2);
    SolidBrush fill(Color(210,87,56,19));
    Point pin[]={{x,y-33},{x+8,y-23},{x,y-6},{x-8,y-23}};
    g.DrawEllipse(&edge,x-15,y-4,30,8);
    g.DrawEllipse(&ring,x-15,y-4,30,8);
    g.FillPolygon(&fill,pin,4);
    g.DrawPolygon(&edge,pin,4);
    g.DrawPolygon(&ring,pin,4);
    g.Restore(saved);
    return {std::min(x-20,cx-half-30),std::min(y-38,cy-16),
            std::max(x+20,cx+half+30),std::max(y+8,cy+16)};
}
void Hud::drawMap(Frame& frame,bool late) {
    auto& [hud,g,world,options,camera,current,count]=frame;
    if (ui.panel==Panel::Map) {
        const auto& config=ui.mapOptionsFile ? *ui.mapOptionsFile : options;
        panels.map(g,width,height,ui,world,*camera,atlas,config,scenery);
        return;
    }
    if (ui.target && width>=320 && height>=160 && ui.panel==Panel::None) {
        if (trail::active && world.player) {
            auto& effect=*trail::active;
            auto& dots=late && output ? output->pendingTrail : effect.fallback;
            const float length=mapDisplay ? float((*mapDisplay)[TrailLength]) : 18.f;
            effect.glow.prepare(effect.guide.current(),*camera,*world.player,scenery,dots,length);
            if (late && output) {
                output->staging.camera=*camera;
                output->staging.view=world.address.view;
            } else {
                effect.glow.draw(dots,g,*camera,width,height,TrailDot::phase(),current,
                                 mapDisplay ? mapDisplay->scale() : 1.f);
            }
        }
        if (questPins) for (size_t i=0;i<questPins->count;++i) {
            int x{},y{};
            if (!camera->project(questPins->points[i],width,height,x,y)) continue;
            y-=18;
            if (x<10 || x>=width-10 || y<10 || y>=height-10) continue;
            questDiamond(g,x,y,8);
            RECT area{x-10,y-10,x+11,y+11};
            UnionRect(&current,&current,&area);
        }
        auto bounds=waypoint(g,*camera,world.player.value_or(camera->eye()),*ui.target);
        UnionRect(&current,&current,&bounds);
    }
}
} // namespace adanos
