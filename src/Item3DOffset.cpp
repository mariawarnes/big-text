#include "Item3DOffset.h"
#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

namespace bigtext {
namespace {
RE::NiPoint3 nativePosition, writtenPosition;
bool haveNative = false;
bool loggedOffset = false;
bool Same(const RE::NiPoint3& a, const RE::NiPoint3& b)
{
    return std::abs(a.x - b.x) < .001f && std::abs(a.y - b.y) < .001f && std::abs(a.z - b.z) < .001f;
}
}

void SetItem3DOffset(double rightPixels, double upPixels, double visibleHeight)
{
    if (REL::Module::IsVR()) return;
    auto* manager = RE::Inventory3DManager::GetSingleton();
    auto* scene = RE::UI3DSceneManager::GetSingleton();
    if (!manager || !scene) return;
    // Leave the zoom (and its animation) entirely to the game.
    const auto& runtime = manager->GetRuntimeData();
    if (runtime.zoomProgress != 0.0f || runtime.startedZoom) return;
    auto& position = manager->itemPos;
    // Anything other than our own last write is the game's position.
    if (!haveNative || !Same(position, writtenPosition)) {
        nativePosition = position;
        haveNative = true;
    }
    // itemPos is camera-relative: x right, y depth, z up.
    const double depth = std::abs(nativePosition.y);
    const double frustum = scene->viewFrustum.fTop - scene->viewFrustum.fBottom;
    RE::NiPoint3 target = nativePosition;
    target.x += static_cast<float>(Item3DUnits(rightPixels, depth, frustum, visibleHeight));
    target.z += static_cast<float>(Item3DUnits(upPixels, depth, frustum, visibleHeight));
    if (!Same(position, target)) position = target;
    writtenPosition = target;
    if (!loggedOffset && (rightPixels != 0 || upPixels != 0)) {
        SKSE::log::info("Item 3D offset: native=({}, {}, {}) frustum={} pixels=({}, {}) target=({}, {}, {})",
            nativePosition.x, nativePosition.y, nativePosition.z, frustum, rightPixels, upPixels,
            target.x, target.y, target.z);
        loggedOffset = true;
    }
}
}
