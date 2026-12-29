// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "Navigation.h"
#include <condition_variable>
#include <mutex>
#include <thread>

namespace adanos::trail {

// Arc length keeps the particles anchored when the hero advances or turns.
struct Path {
    Route points;
    std::vector<float> metres;
    size_t cursor{};
    float progress{};

    explicit Path(Route route={}) : points(std::move(route)) {
        metres.resize(points.size());
        for (size_t i=1;i<points.size();++i)
            metres[i]=metres[i-1]+std::sqrt((points[i]-points[i-1]).squared());
    }

    bool follow(Vec3 hero) {
        if (points.empty()) return false;
        size_t closest=cursor;
        float best=(points[cursor]-hero).squared();
        for (size_t i=cursor+1;i<points.size() && metres[i]<metres[cursor]+5.f;++i) {
            const float distance=(points[i]-hero).squared();
            if (distance<best) {
                best=distance;
                closest=i;
            }
        }
        if (best>4.f) return false;
        cursor=closest;
        // Project onto the two neighbouring segments to avoid jumps at mesh samples.
        progress=metres[cursor];
        for (size_t i=cursor ? cursor-1 : 0;i<=cursor && i+1<points.size();++i) {
            Vec3 edge=points[i+1]-points[i];
            if (edge.squared()<1e-8f) continue;
            float t=std::clamp((hero-points[i]).dot(edge)/edge.squared(),0.f,1.f);
            float delta=(points[i]+edge*t-hero).squared();
            if (delta<best) {
                best=delta;
                progress=metres[i]+t*(metres[i+1]-metres[i]);
            }
        }
        return true;
    }

    Vec3 at(float distance) const {
        auto end=std::upper_bound(metres.begin(),metres.end(),distance);
        if (end==metres.end()) return points.back();
        const size_t i=end-metres.begin();
        if (!i) return points.front();
        float t=(distance-metres[i-1])/(metres[i]-metres[i-1]);
        return points[i-1]+(points[i]-points[i-1])*t;
    }
};

// The worker owns Detour and receives only copied coordinates. No pointers to game memory.
class Guide {
    struct Request { Vec3 from, goal; uint64_t serial; };
    fs::path directory, logFile;
    std::mutex mutex;
    std::condition_variable_any wake;
    std::optional<Request> request;
    std::optional<Path> result;
    uint64_t generation{};
    std::optional<Vec3> goal;
    Vec3 origin{};
    bool computing=false;
    Path route;
    std::jthread worker; // Destroy first, before any of the state it uses.

    void run(std::stop_token stop) {
        std::unique_ptr<Navigation> nav;
        bool attempted=false;
        while (!stop.stop_requested()) {
            std::unique_lock lock(mutex);
            if (!wake.wait(lock,stop,[&]{return request.has_value();})) return;
            auto job=*request;
            request.reset();
            lock.unlock();

            Path ready;
            try {
                if (!attempted) {
                    attempted=true;
                    auto file=selectCache(directory/L"cache/navmesh");
                    auto mesh=std::make_unique<Navigation>();
                    if (!file.empty() && mesh->load(file,stop)) nav=std::move(mesh);
                    if (stop.stop_requested()) return;
                    if (!logFile.empty()) std::ofstream(logFile,std::ios::app)
                        <<"ItemMap | GoldenTrail | "<<(nav ? "loaded " : "unavailable ")<<file.filename().string()<<'\n';
                }
                lock.lock();
                if (job.serial!=generation) continue;
                lock.unlock();
                if (nav) ready=Path(nav->path(job.from,job.goal));
                if (nav && !logFile.empty()) {
                    std::ofstream log(logFile,std::ios::app);
                    log<<"ItemMap | GoldenTrail | samples="<<ready.points.size()
                       <<" metres="<<(ready.metres.empty() ? 0.f : ready.metres.back());
                    if (ready.points.empty())
                        log<<" from="<<job.from.x<<','<<job.from.y<<','<<job.from.z
                           <<" goal="<<job.goal.x<<','<<job.goal.y<<','<<job.goal.z;
                    log<<'\n';
                }
            } catch (const std::exception&) {
                nav.reset();
            }
            lock.lock();
            if (job.serial==generation) result=std::move(ready);
        }
    }

    void submit(Vec3 from,Vec3 to,bool keep=false) {
        if (!keep) route=Path{};
        goal=to;
        origin=from;
        computing=true;
        {
            std::lock_guard lock(mutex);
            result.reset();
            request=Request{from,to,++generation};
        }
        wake.notify_one();
    }

public:
    explicit Guide(fs::path dir,fs::path log={}) : directory(std::move(dir)), logFile(std::move(log)),
        worker([this](std::stop_token s){run(s);}) {}

    void clear() {
        goal.reset();
        computing=false;
        route=Path{};
        std::lock_guard lock(mutex);
        ++generation;
        request.reset();
        result.reset();
    }

    // True permits Core's arrival check. A nearby target across a ravine can
    // still require a long walk, so wait for the full route before clearing it.
    bool update(Vec3 from,Vec3 to) {
        if (!goal || (to-*goal).squared()>100.f) {
            submit(from,to);
            return false;
        }
        if (computing) {
            std::lock_guard lock(mutex);
            if (!result) {
                if (!route.points.empty() && !route.follow(from)) route=Path{};
                return false;
            }
            route=std::move(*result);
            result.reset();
            computing=false;
        }
        // Core clears on target changes. For a walking NPC keep the previous
        // path while one new route is computed, ignoring sub-step motion.
        if ((to-*goal).squared()>.75f*.75f) {
            submit(from,to,route.follow(from));
            return false;
        }
        if (route.points.empty()) {
            if ((from-origin).squared()>25.f) submit(from,to);
            return !computing;
        }
        if (!route.follow(from)) {
            submit(from,to);
            return false;
        }
        return route.metres.back()-route.progress<3.2f;
    }

    const Path& current() const { return route; }
    bool pending() const { return computing; }
    bool unavailable() const { return goal && !computing && route.points.empty(); }
};
} // namespace adanos::trail
