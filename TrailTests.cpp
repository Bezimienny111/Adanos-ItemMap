// SPDX-License-Identifier: MPL-2.0
#include "GoldenTrail.h"
#include <cassert>
#include <chrono>
#include <cstdio>

using namespace adanos;
using namespace adanos::trail;
using namespace std::chrono_literals;

static void rendering() {
    Gdiplus::Bitmap surface(1280,720,PixelFormat32bppPARGB);
    Gdiplus::Graphics g(&surface);
    g.Clear(Gdiplus::Color(255,43,48,37));
    Camera camera{};
    camera.m[0]=.9f;
    camera.m[5]=1.6f;
    camera.m[11]=1;
    camera.m[12]=.8f;
    camera.m[13]=-3.2f;
    camera.m[15]=3;
    assert(camera.valid());
    Route points;
    for (int i=0;i<100;++i) {
        float z=i*.25f;
        points.push_back({2.f*std::sin(.4f*z),0,z});
    }
    trail::Path route(std::move(points));
    Glow glow;
    RECT bounds{};
    std::vector<TrailDot> dots;
    glow.prepare(route,camera,{0,0,0},Scenery{},dots);
    assert(!dots.empty() && dots.size()<=TrailDot::capacity);
    std::vector<TrailDot> shortDots,longDots;
    glow.prepare(route,camera,{0,0,0},Scenery{},shortDots,6.f);
    Route road;
    for (int i=0;i<200;++i) road.push_back({2,0,i*.25f});
    glow.prepare(trail::Path(std::move(road)),camera,{0,0,0},Scenery{},longDots,36.f);
    assert(!shortDots.empty() && shortDots.back().metres<6 && shortDots.size()<dots.size());
    assert(longDots.back().metres>35 && longDots.size()>64 && longDots.size()<=TrailDot::capacity);
    Scenery scene;
    scene.grids.push_back({1,1,1,{1}});
    scene.buildings.push_back({0,{80,-4,40},{90,4,50},{},{}});
    scene.buildings.push_back({0,{-5,-4,3},{5,4,4},{},{}});
    std::vector<TrailDot> occluded;
    glow.prepare(route,camera,{0,0,0},scene,occluded);
    const auto eye=camera.eye();
    auto expected=std::count_if(dots.begin(),dots.end(),[&](const TrailDot& dot) {
        return !scene.blocked(eye,dot.point,std::sqrt((dot.point-eye).squared()));
    });
    assert(occluded.size()==size_t(expected) && !occluded.empty() && occluded.size()<dots.size());
    TrailDot::Sprite a{},b{};
    assert(dots.front().project(camera,1280,720,0.f,a));
    assert(dots.front().project(camera,1280,720,.125f,b));
    assert(a.x==b.x && a.y==b.y && a.opacity!=b.opacity && a.radius<=13);
    assert(dots.front().project(camera,1280,720,0.f,b,2.5f));
    assert(b.radius==a.radius*2.5f && b.opacity==a.opacity && b.x==a.x && b.y==a.y);
    puts("Trail range 6-36 m and 250 percent size OK");
    glow.draw(dots,g,camera,1280,720,1.f,bounds);
    assert(bounds.right-bounds.left>120 && bounds.bottom-bounds.top>100);
    assert(bounds.left>=0 && bounds.top>=0 && bounds.right<=1280 && bounds.bottom<=720);
    Gdiplus::Color pixel;
    int peak=0;
    for (int y=bounds.top;y<bounds.bottom;++y) for (int x=bounds.left;x<bounds.right;++x) {
        surface.GetPixel(x,y,&pixel);
        peak=std::max(peak,int(pixel.GetRed()));
    }
    printf("Trail preview: %zu dots, peak red %d/255, stable anchors OK\n",dots.size(),peak);
    assert(peak>85 && peak<205);
    const CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    surface.Save(L"TrailPreview.png",&png);
}

static void testCache(const fs::path& dir) {
    const auto file=selectCache(dir/L"cache/navmesh");
    assert(!file.empty());
    Vec3 a{-.687f,-1.698f,-2.652f}, b{-11.021f,-1.698f,-11.719f};
    Vec3 farSide{45.546f,-2.348f,41.514f};
    {
        Navigation nav;
        auto now=std::chrono::steady_clock::now();
        assert(nav.load(file));
        printf("Mesh ready in %.1f ms\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-now).count());
        assert(nav.path(a,{a.x,300,a.z}).empty());
        if (!file.stem().wstring().starts_with(L"navmesh-a34aa0f0")) return;
        auto top=nav.snap({-2.287f,-34.759f,-125.352f},true);
        auto bottom=nav.snap({-2.287f,-39.09f,-125.352f},true);
        assert(top.ref && bottom.ref && top.point.y-bottom.point.y>4.f);
        const Vec3 indoor{-25.66f,-1.75f,-3.506f};
        for (auto route:{nav.path(a,indoor),nav.path(indoor,a)}) {
            assert(!route.empty());
            for (auto threshold:{Vec3{-19.06f,-1.59f,-10.62f},Vec3{-17.29f,-1.70f,-9.68f}})
                assert(std::any_of(route.begin(),route.end(),[&](Vec3 p){return (p-threshold).squared()<.4f*.4f;}));
            for (size_t i=1;i<route.size();++i)
                assert((route[i]-route[i-1]).squared()<.8f*.8f);
            trail::Path walk(route);
            for (auto point:route) assert(walk.follow(point));
            assert(walk.metres.back()-walk.progress<.1f);
            printf("Ardea: threshold crossing, %zu samples OK\n",route.size());
        }
        trail::Path detour(nav.path(a,b));
        assert(detour.points.size()>40 && detour.metres.back()>20);
        for (auto dest:{b,farSide,Vec3{-53.171f,-21.997f,-40.086f}}) {
            for (auto route:{nav.path(a,dest),nav.path(dest,a)}) {
                assert(!route.empty());
                for (size_t i=1;i<route.size();++i)
                    assert((route[i]-route[i-1]).squared()<.8f*.8f);
            }
        }
    }
    Guide guide(dir);
    assert(!guide.update(a,farSide));
    guide.clear();
    assert(!guide.update(a,b));
    auto limit=std::chrono::steady_clock::now()+10s;
    while (guide.pending() && std::chrono::steady_clock::now()<limit) {
        std::this_thread::sleep_for(10ms);
        assert(!guide.update(a,b));
    }
    assert(!guide.current().points.empty());
    assert((guide.current().points.back()-b).squared()<1.f);
    assert(!guide.update(a,b+Vec3{.1f,0,0}) && !guide.pending());
    assert(!guide.update(a,b+Vec3{1,0,0}) && guide.pending() && !guide.current().points.empty());
    guide.clear();
    assert(!guide.update(farSide,b) && guide.pending());
    guide.clear();
    assert(!guide.pending() && guide.current().points.empty());
    puts("Ardea: routes, levels, cancellation, replanning OK");
}

int wmain(int argc,wchar_t** argv) {
    assert(!validHeader(CacheHeader{}));
    {
        Guide missing(L"missing-map-test");
        assert(!missing.update({},{50,0,0}));
        for (int i=0;i<1000 && missing.pending();++i) {
            std::this_thread::sleep_for(1ms);
            missing.update({},{50,0,0});
        }
        assert(missing.unavailable());
        missing.clear();
        assert(!missing.unavailable());
    }
    trail::Path path({{0,0,0},{1,0,0},{1,0,1},{1,0,2}});
    assert(path.at(1.5f).z==.5f);
    assert(path.follow({.49f,0,0}) && std::abs(path.progress-.49f)<.001f);
    assert(path.follow({.51f,0,0}) && std::abs(path.progress-.51f)<.001f);
    assert(path.follow({1,0,1}) && path.cursor==2);
    assert(!path.follow({6,0,1}));
    ULONG_PTR token{};
    Gdiplus::GdiplusStartupInput input;
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    rendering();
    Gdiplus::GdiplusShutdown(token);
    if (argc>=2) testCache(argv[1]);
}
