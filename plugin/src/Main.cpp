// ======================================================================================
// Mod Name: SpudUtils
// Author: Spuddeh
// Description: Loads the modules and registers the natives behind the script API.
// Mod Version: 0.1.0
// Credits: RED4ext by WopsS.
// ======================================================================================

#include "Plugin.hpp"
#include "WorldSpeed.hpp"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace spudutils
{
const RED4ext::v1::Sdk* g_sdk = nullptr;
RED4ext::v1::PluginHandle g_handle = nullptr;

// UniversalRelocBase::Resolve closes the game on a missing hash; this returns 0.
uintptr_t ResolveByHash(uint32_t aHash)
{
    using ResolveFn = uintptr_t (*)(uint32_t);
    const HMODULE red4ext = GetModuleHandleW(L"RED4ext.dll");
    const auto resolve =
        red4ext ? reinterpret_cast<ResolveFn>(GetProcAddress(red4ext, "RED4ext_ResolveAddress")) : nullptr;
    return resolve ? resolve(aHash) : 0;
}

HookEntry ByExport(const wchar_t* aDll, const char* aName, void* aDetour, void** aOriginal)
{
    const HMODULE dll = GetModuleHandleW(aDll);
    auto* target = dll ? reinterpret_cast<uint8_t*>(GetProcAddress(dll, aName)) : nullptr;
    return {aName, target, nullptr, 0, aDetour, aOriginal};
}

bool AttachGroup(const char* aGroup, std::initializer_list<HookEntry> aHooks)
{
    for (const auto& hook : aHooks)
    {
        if (!hook.target || (hook.prologue && std::memcmp(hook.target, hook.prologue, hook.prologueSize) != 0))
        {
            g_sdk->logger->ErrorF(g_handle, "%s: %s not found or not the expected code - group not hooked", aGroup, hook.name);
            return false;
        }
    }
    for (auto it = aHooks.begin(); it != aHooks.end(); ++it)
    {
        if (!g_sdk->hooking->Attach(g_handle, it->target, it->detour, it->original))
        {
            g_sdk->logger->ErrorF(g_handle, "%s: %s could not be hooked - group removed", aGroup, it->name);
            while (it != aHooks.begin())
            {
                --it;
                g_sdk->hooking->Detach(g_handle, it->target);
            }
            return false;
        }
    }
    g_sdk->logger->InfoF(g_handle, "%s: %zu hooked", aGroup, aHooks.size());
    return true;
}

namespace
{
void SpudUtils_Version(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, RED4ext::CString* aOut,
                       const RED4ext::rtti::IType*)
{
    ++aFrame->code;
    if (aOut)
    {
        *aOut = RED4ext::CString(kModVersion);
    }
}

void SpudUtils_AtLeast(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut, const RED4ext::rtti::IType*)
{
    int32_t wanted[3] = {};
    for (auto& part : wanted)
    {
        RED4ext::GetParameter(aFrame, &part);
    }
    ++aFrame->code;
    if (aOut)
    {
        constexpr int32_t mine[3] = {SPUDUTILS_VERSION_PARTS};
        *aOut = !std::lexicographical_compare(std::begin(mine), std::end(mine), std::begin(wanted), std::end(wanted));
    }
}

void RegisterNatives()
{
    SPUDUTILS_NATIVE(SpudUtils_Version, "String");
    SPUDUTILS_NATIVE(SpudUtils_AtLeast, "Bool", {"Int32", "major"}, {"Int32", "minor"}, {"Int32", "patch"});
    worldspeed::RegisterNatives();
}
} // namespace
} // namespace spudutils

RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* aInfo)
{
    aInfo->name = L"SpudUtils";
    aInfo->author = L"Spuddeh";
    aInfo->version = RED4EXT_V1_SEMVER(0, 1, 0);
    aInfo->runtime = RED4EXT_V1_RUNTIME_VERSION_INDEPENDENT;
    aInfo->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports()
{
    return RED4EXT_API_VERSION_1;
}

// The natives are registered even when no hook attaches: the scripts declare them, and a declared native
// that does not exist stops the game's scripts from loading.
RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle aHandle, RED4ext::v1::EMainReason aReason,
                                        const RED4ext::v1::Sdk* aSdk)
{
    if (aReason == RED4ext::v1::EMainReason::Load)
    {
        spudutils::g_sdk = aSdk;
        spudutils::g_handle = aHandle;
        spudutils::worldspeed::Attach();
        RED4ext::CRTTISystem::Get()->AddPostRegisterCallback(&spudutils::RegisterNatives);
    }
    return true;
}
