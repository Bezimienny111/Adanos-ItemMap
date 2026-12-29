// SPDX-License-Identifier: MPL-2.0
#include "ItemMap.h"

namespace adanos {
extern "C" __declspec(dllexport) QuestPinsV1* GetAdanosQuestPinsV1() {
    static QuestPinsV1 pins;
    questPins=&pins;
    return questPins;
}

extern "C" __declspec(dllexport) void EnableAdanosMapLayersV1() {
    mapLayers=true;
}

extern "C" __declspec(dllexport) const PluginV1* GetAdanosPluginV1() {
    static const PluginV1 api{.tab=MapTab,.draw=[](Frame& frame){frame.hud.drawMap(frame);}};
    return &api;
}

// Older Core versions use the GDI+ callback above and their original HudSurface.
extern "C" __declspec(dllexport) void DrawAdanosMapV2(Frame& frame) {
    frame.hud.drawMap(frame,true);
}

extern "C" __declspec(dllexport) MapDisplayV1* GetAdanosMapDisplayV1() {
    static MapDisplayV1 display;
    mapDisplay=&display;
    return mapDisplay;
}

extern "C" __declspec(dllexport) TrailV1* GetAdanosTrailV1() {
    static TrailV1 api{1,
        [](const wchar_t* directory,Vec3 from,Vec3 goal) {
            try {
                if (!trail::active) trail::active=std::make_unique<trail::GoldenTrail>(directory);
                return trail::active->guide.update(from,goal);
            } catch (const std::exception&) {
                return true;
            }
        },
        [](bool release) {
            if (release) trail::active.reset();
            else if (trail::active) trail::active->guide.clear();
        }};
    return &api;
}
} // namespace adanos
