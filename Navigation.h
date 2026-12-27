// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "World.h"
#include <DetourNavMeshQuery.h>
#include <DetourAlloc.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

namespace adanos::trail {
namespace fs=std::filesystem;
using Route=std::vector<Vec3>;

struct CacheHeader {
    char magic[8];
    uint32_t version;
    char hash[64];
    Vec3 low, high;
    dtNavMeshParams params;
    uint32_t tiles;
};
static_assert(sizeof(CacheHeader)==132 && sizeof(dtMeshHeader)==100 && sizeof(dtLink)==16);
static_assert(sizeof(dtPoly)==32 && sizeof(Vec3)==12);

inline bool human(const dtMeshHeader& h) {
    return h.magic==DT_NAVMESH_MAGIC && h.version==DT_NAVMESH_VERSION &&
           std::abs(h.walkableHeight-1.90f)<.01f && std::abs(h.walkableRadius-.35f)<.01f &&
           std::abs(h.walkableClimb-.65f)<.01f;
}

inline bool validHeader(const CacheHeader& h) {
    const auto& p=h.params;
    if (std::memcmp(h.magic,"G3NAVMSH",8) || h.version!=5 || !h.tiles || h.tiles>65536 ||
        p.maxTiles<int(h.tiles) || p.maxTiles>131072 || p.maxPolys<1 || p.maxPolys>(1<<20) ||
        std::abs(p.tileWidth-25.6f)>.001f || p.tileWidth!=p.tileHeight ||
        !(h.low.squared()<1e8f && h.high.squared()<1e8f && h.low.x<h.high.x &&
          h.low.y<h.high.y && h.low.z<h.high.z) || std::memcmp(&h.low,p.orig,sizeof(Vec3))) return false;
    for (char c:h.hash) if (!(c>='0' && c<='9') && !(c>='a' && c<='f')) return false;
    return true;
}

template<class T> bool read(std::istream& f,T& out) {
    return bool(f.read(reinterpret_cast<char*>(&out),sizeof(out)));
}

inline fs::path selectCache(const fs::path& folder) {
    fs::path chosen;
    if (!fs::is_directory(folder)) return {};
    for (const auto& entry:fs::directory_iterator(folder)) {
        const auto& path=entry.path();
        if (!path.filename().wstring().starts_with(L"navmesh-") || path.extension()!=L".bin" ||
            !entry.is_regular_file() || entry.file_size()>256ull*1024*1024) continue;
        std::ifstream file(path,std::ios::binary);
        CacheHeader h{};
        uint32_t size{};
        dtMeshHeader first{};
        if (!read(file,h) || !validHeader(h) || !read(file,size) || size<sizeof(first) ||
            !read(file,first) || !human(first) ||
            path.stem().string()!="navmesh-"+std::string(h.hash,32)) continue;
        if (!chosen.empty()) return {}; // No reliable tie-breaker after a change of mods.
        chosen=path;
    }
    return chosen;
}

// Detour reconstructs links in place. Validate the serialized sections and their
// cross-references first. Only the private copy is changed, never Adanos's cache.
inline bool validateTile(unsigned char* data,size_t bytes,const dtNavMeshParams& p) {
    if (bytes<sizeof(dtMeshHeader)) return false;
    auto& h=*reinterpret_cast<dtMeshHeader*>(data);
    if (!human(h) || h.x<0 || h.y<0 || h.x>1024 || h.y>1024 || h.layer<0 || h.layer>255 ||
        h.polyCount<1 || h.polyCount>std::min(p.maxPolys,8192) || h.vertCount<3 || h.vertCount>65535 ||
        h.maxLinkCount<1 || h.maxLinkCount>131072 || h.detailMeshCount<1 ||
        h.detailMeshCount!=h.offMeshBase || h.offMeshBase>h.polyCount ||
        h.offMeshConCount!=h.polyCount-h.offMeshBase || h.detailVertCount<0 || h.detailVertCount>65535 ||
        h.detailTriCount<1 || h.detailTriCount>131072 || h.bvNodeCount<0 || h.bvNodeCount>2*h.polyCount ||
        !(h.bvQuantFactor>0 && h.bvQuantFactor<1000)) return false;
    for (int i=0;i<3;++i)
        if (!(h.bmin[i]>=-10000 && h.bmin[i]<=h.bmax[i] && h.bmax[i]<=10000)) return false;
    if (std::abs(p.orig[0]+h.x*p.tileWidth-h.bmin[0])>.1f ||
        std::abs(p.orig[2]+h.y*p.tileHeight-h.bmin[2])>.1f) return false;

    const size_t expected=sizeof(h)+12ull*(h.vertCount+h.detailVertCount)+sizeof(dtPoly)*h.polyCount+
        sizeof(dtLink)*h.maxLinkCount+sizeof(dtPolyDetail)*h.detailMeshCount+4ull*h.detailTriCount+
        sizeof(dtBVNode)*h.bvNodeCount+sizeof(dtOffMeshConnection)*h.offMeshConCount;
    if (expected!=bytes) return false;
    auto* vertices=reinterpret_cast<Vec3*>(data+sizeof(h));
    auto* polygons=reinterpret_cast<dtPoly*>(vertices+h.vertCount);
    auto* details=reinterpret_cast<dtPolyDetail*>(reinterpret_cast<unsigned char*>(polygons+h.polyCount)+
                                                   sizeof(dtLink)*h.maxLinkCount);
    auto* extra=reinterpret_cast<Vec3*>(details+h.detailMeshCount);
    auto* triangles=reinterpret_cast<unsigned char*>(extra+h.detailVertCount);
    auto* nodes=reinterpret_cast<dtBVNode*>(triangles+4*h.detailTriCount);
    auto* connections=reinterpret_cast<dtOffMeshConnection*>(nodes+h.bvNodeCount);
    for (int i=0;i<h.vertCount;++i) if (!(vertices[i].squared()<1e8f)) return false;
    for (int i=0;i<h.detailVertCount;++i) if (!(extra[i].squared()<1e8f)) return false;
    for (int i=0;i<h.bvNodeCount;++i)
        if (nodes[i].i>=h.offMeshBase || nodes[i].i<i-h.bvNodeCount) return false;
    for (int i=0;i<h.polyCount;++i) {
        auto& poly=polygons[i];
        const bool special=i>=h.offMeshBase;
        if (poly.getType()!=(special ? DT_POLYTYPE_OFFMESH_CONNECTION : DT_POLYTYPE_GROUND) ||
            (special ? poly.vertCount!=2 : poly.vertCount<3 || poly.vertCount>DT_VERTS_PER_POLYGON)) return false;
        for (int j=0;j<poly.vertCount;++j) {
            unsigned n=poly.neis[j];
            if (poly.verts[j]>=h.vertCount || (n&DT_EXT_LINK ? (n&0x7fff)>7 : n>unsigned(h.offMeshBase)))
                return false;
        }
        if (special) {
            const auto& link=connections[i-h.offMeshBase];
            if (link.poly!=i || !(link.rad>0 && link.rad<=h.walkableHeight) ||
                (link.side!=0xff && link.side>7) || link.flags>DT_OFFMESH_CON_BIDIR) return false;
            Vec3 start{link.pos[0],link.pos[1],link.pos[2]}, end{link.pos[3],link.pos[4],link.pos[5]};
            if (!(start.squared()<1e8f && end.squared()<1e8f)) return false;
            // Keep short two-way door links. Leave steep or scripted crossings out of walking routes.
            if (link.flags!=DT_OFFMESH_CON_BIDIR || std::abs(start.y-end.y)>h.walkableClimb ||
                (end-start).squared()>3.25f*3.25f) poly.flags=0;
            continue;
        }
        const auto& d=details[i];
        if (uint64_t(d.vertBase)+d.vertCount>unsigned(h.detailVertCount) || !d.triCount ||
            uint64_t(d.triBase)+d.triCount>unsigned(h.detailTriCount)) return false;
        for (unsigned j=d.triBase;j<d.triBase+d.triCount;++j)
            for (int k=0;k<3;++k) if (triangles[4*j+k]>=poly.vertCount+d.vertCount) return false;
    }
    return true;
}

class Navigation {
    dtNavMesh mesh;
    dtNavMeshQuery query;
    dtQueryFilter filter;

public:
    bool load(const fs::path& path,std::stop_token stop={}) {
        std::ifstream file(path,std::ios::binary);
        CacheHeader h{};
        if (!read(file,h) || !validHeader(h) || dtStatusFailed(mesh.init(&h.params))) return false;
        for (uint32_t i=0;i<h.tiles;++i) {
            uint32_t bytes{};
            if (stop.stop_requested() || !read(file,bytes) || bytes<sizeof(dtMeshHeader) || bytes>4*1024*1024)
                return false;
            std::unique_ptr<unsigned char,decltype(&dtFree)> tile(
                static_cast<unsigned char*>(dtAlloc(bytes,DT_ALLOC_PERM)),dtFree);
            if (!tile || !file.read(reinterpret_cast<char*>(tile.get()),bytes) ||
                !validateTile(tile.get(),bytes,h.params) ||
                dtStatusFailed(mesh.addTile(tile.get(),int(bytes),DT_TILE_FREE_DATA,0,nullptr))) return false;
            tile.release();
        }
        return file.peek()==EOF && dtStatusSucceed(query.init(&mesh,65535));
    }

    struct Spot { dtPolyRef ref{}; Vec3 point{}; };

    Spot snap(Vec3 pos,bool destination) const {
        if (!(pos.squared()<1e8f)) return {};
        const float reach=destination ? 2.4f : 1.4f;
        const float extents[]{reach,2.f,reach};
        Spot spot;
        if (dtStatusFailed(query.findNearestPoly(&pos.x,extents,&filter,&spot.ref,&spot.point.x)) || !spot.ref)
            return {};
        const auto delta=spot.point-pos;
        if (std::hypot(delta.x,delta.z)>reach || std::abs(delta.y)>2.f) return {};
        return spot;
    }

    Route path(Vec3 from,Vec3 goal) const {
        auto a=snap(from,false), b=snap(goal,true);
        if (!a.ref || !b.ref) return {};
        constexpr int capacity=8192;
        std::vector<dtPolyRef> corridor(capacity);
        int n=0;
        auto status=query.findPath(a.ref,b.ref,&a.point.x,&b.point.x,&filter,corridor.data(),&n,capacity);
        if (!dtStatusSucceed(status) || (status&(DT_PARTIAL_RESULT|DT_BUFFER_TOO_SMALL|DT_OUT_OF_NODES)) ||
            !n || corridor[n-1]!=b.ref) return {};
        Route corners(n+2);
        std::vector<dtPolyRef> polygons(n+2);
        int count=0;
        status=query.findStraightPath(&a.point.x,&b.point.x,corridor.data(),n,&corners[0].x,nullptr,
                                      polygons.data(),&count,n+2,DT_STRAIGHTPATH_ALL_CROSSINGS);
        if (!dtStatusSucceed(status) || (status&(DT_PARTIAL_RESULT|DT_BUFFER_TOO_SMALL)) || count<2) return {};
        Route points;
        for (int i=0;i<count-1;++i) {
            auto delta=corners[i+1]-corners[i];
            const float length=std::sqrt(delta.squared());
            if (!(length<100.f) || !polygons[i]) return {};
            const int steps=std::max(1,int(std::ceil(length/.32f)));
            for (int j=0;j<steps;++j) {
                Vec3 point=corners[i]+delta*(float(j)/steps);
                float y{};
                if (dtStatusSucceed(query.getPolyHeight(polygons[i],&point.x,&y))) point.y=y;
                if (points.empty() || (point-points.back()).squared()>.0001f) points.push_back(point);
            }
        }
        points.push_back(b.point);
        return points;
    }
};
} // namespace adanos::trail
