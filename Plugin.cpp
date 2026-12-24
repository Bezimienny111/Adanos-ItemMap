#include "ItemMap.h"

namespace adanos {
extern "C" __declspec(dllexport) const PluginV1* GetAdanosPluginV1() {
    static const PluginV1 api{.tab=MapTab,.draw=[](Frame& frame){frame.hud.drawMap(frame);}};
    return &api;
}
} // namespace adanos
