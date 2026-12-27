// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Trail.h"
#include "HudSurface.h"
#include "Scenery.h"
#include <windows.h>
#include <gdiplus.h>

namespace adanos::trail {

class Glow {
    Gdiplus::Bitmap mist{48,48,PixelFormat32bppPARGB};
public:
    Glow() {
        for (int y=0;y<48;++y) for (int x=0;x<48;++x) {
            float u=(x-23.5f)/24.f,v=(y-23.5f)/24.f;
            float edge=std::max(0.f,1.f-u*u-v*v);
            float core=std::max(0.f,1.f-20.f*(u*u+v*v));
            float light=.34f*edge*edge*edge+.66f*core*core;
            mist.SetPixel(x,y,Gdiplus::Color(BYTE(255*light),255,211,113));
        }
    }

    void prepare(const Path& path,const Camera& camera,Vec3 hero,const Scenery& scene,
                 std::vector<TrailDot>& dots,float length=18.f) const {
        dots.clear();
        if (path.points.empty()) return;
        const Vec3 eye=camera.eye();
        float minX=eye.x,maxX=eye.x,minZ=eye.z,maxZ=eye.z;
        const float start=path.progress,end=std::min(start+length,path.metres.back());
        constexpr float spacing=.32f;
        static_assert(spacing*TrailDot::capacity>36.f);
        for (int i=int(start/spacing);i*spacing<end;++i) {
            const float distance=i*spacing;
            float fade=std::min({1.f,(distance-start-.55f)*.85f,(end-distance)*.38f});
            if (fade<=0) continue;
            const Vec3 p=path.at(distance)+Vec3{0,.10f,0};
            if (behindPerson(eye,p,hero)) continue;
            minX=std::min(minX,p.x);
            maxX=std::max(maxX,p.x);
            minZ=std::min(minZ,p.z);
            maxZ=std::max(maxZ,p.z);
            dots.push_back({p,distance,fade*fade*(3.f-2.f*fade)});
        }
        // Reject distant buildings once for the entire trail before testing individual rays.
        for (const auto& building:scene.buildings) {
            if (dots.empty()) break;
            if (building.low.x>maxX || building.high.x<minX || building.low.z>maxZ || building.high.z<minZ)
                continue;
            std::erase_if(dots,[&](const TrailDot& dot) {
                return building.blocks(eye,dot.point,std::sqrt((dot.point-eye).squared()),scene.grids[building.grid]);
            });
        }
    }

    // Windowed overlay and API 1 fallback. Match the radial profile of the DX12 shader.
    void draw(const std::vector<TrailDot>& dots,Gdiplus::Graphics& g,const Camera& camera,
              int width,int height,float seconds,RECT& dirty,float scale=1.f) {
        if (dots.empty()) return;
        using namespace Gdiplus;
        auto saved=g.Save();
        g.SetInterpolationMode(InterpolationModeBilinear);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        ColorMatrix tint{};
        for (int i=0;i<5;++i) tint.m[i][i]=1.f;
        ImageAttributes attrs;
        for (const auto& dot:dots) {
            TrailDot::Sprite sprite{};
            if (!dot.project(camera,width,height,seconds,sprite,scale)) continue;
            const auto [x,y,r,alpha]=sprite;
            tint.m[3][3]=alpha;
            attrs.SetColorMatrix(&tint);
            g.DrawImage(&mist,RectF(x-r,y-r,2*r,2*r),0.f,0.f,48.f,48.f,UnitPixel,&attrs);
            RECT box{std::max(0,int(x-r)-2),std::max(0,int(y-r)-2),
                     std::min(width,int(x+r)+3),std::min(height,int(y+r)+3)};
            UnionRect(&dirty,&dirty,&box);
        }
        g.Restore(saved);
    }
};

struct GoldenTrail {
    Glow glow;
    std::vector<TrailDot> fallback;
    Guide guide;
    explicit GoldenTrail(const fs::path& dir) : guide(dir,dir/L"AdanosPlugins.log") {}
};
inline std::unique_ptr<GoldenTrail> active;
} // namespace adanos::trail
