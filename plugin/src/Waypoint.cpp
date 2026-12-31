// ======================================================================================
// Mod Name: SpudUtils
// Author: Spuddeh
// Description: Waypoint: makes a map pin the tracked waypoint, with its GPS route.
// Mod Version: 0.2.0
// Credits: RED4ext by WopsS.
// ======================================================================================
//
// The engine queues MappinSystem::SetMappinTracked behind RegisterMappin, so a pin registered and tracked in
// the same frame is tracked once it exists. The game gives script no call for it.

#include "Waypoint.hpp"
#include "Plugin.hpp"

#include <RED4ext/Scripting/Natives/Generated/game/NewMappinID.hpp>

#include <cstring>

namespace spudutils::waypoint
{
namespace
{
// game::mappins::MappinSystem::SetMappinTracked(NewMappinID, bool)
constexpr uint32_t kHashSetMappinTracked = 0x9010191B;

// First bytes of the function on each supported game version.
constexpr uint8_t kPrologue251[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x4C, 0x89, 0x74, 0x24, 0x20, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B, 0xF9, 0x4C, 0x8D, 0xB1, 0xC0, 0x02, 0x00, 0x00};
constexpr uint8_t kPrologue250[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08, 0x48, 0x89, 0x68, 0x10, 0x48, 0x89, 0x70, 0x18, 0x48, 0x89, 0x78, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0xDA, 0x48, 0x8B, 0xF1, 0xBA, 0x28, 0x00, 0x00, 0x00};

using SetMappinTrackedFn = void (*)(void* aSystem, uint64_t aId, bool aForce);
SetMappinTrackedFn g_setMappinTracked = nullptr;

void SpudUtils_WaypointTrack(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut, const RED4ext::rtti::IType*)
{
    RED4ext::Handle<RED4ext::IScriptable> system;
    RED4ext::game::NewMappinID id{};
    RED4ext::GetParameter(aFrame, &system);
    RED4ext::GetParameter(aFrame, &id);
    ++aFrame->code;

    const bool asked = g_setMappinTracked && system && id.value != 0;
    if (asked)
    {
        g_setMappinTracked(system.GetPtr(), id.value, false);
    }
    if (aOut)
    {
        *aOut = asked;
    }
}

void SpudUtils_WaypointAvailable(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut,
                                 const RED4ext::rtti::IType*)
{
    ++aFrame->code;
    if (aOut)
    {
        *aOut = g_setMappinTracked != nullptr;
    }
}
} // namespace

void Attach()
{
    const auto* target = reinterpret_cast<const uint8_t*>(ResolveByHash(kHashSetMappinTracked));
    if (!target || (std::memcmp(target, kPrologue251, sizeof(kPrologue251)) != 0 &&
                    std::memcmp(target, kPrologue250, sizeof(kPrologue250)) != 0))
    {
        g_sdk->logger->Error(g_handle, "Waypoint: SetMappinTracked not found or not the expected code");
        return;
    }
    g_setMappinTracked = reinterpret_cast<SetMappinTrackedFn>(reinterpret_cast<uintptr_t>(target));
    g_sdk->logger->Info(g_handle, "Waypoint: ready");
}

void RegisterNatives()
{
    SPUDUTILS_NATIVE(SpudUtils_WaypointTrack, "Bool", {"handle:gamemappinsMappinSystem", "system"}, {"gameNewMappinID", "id"});
    SPUDUTILS_NATIVE(SpudUtils_WaypointAvailable, "Bool");
}
} // namespace spudutils::waypoint
