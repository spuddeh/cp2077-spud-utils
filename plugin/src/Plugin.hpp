// ======================================================================================
// Mod Name: SpudUtils
// Author: Spuddeh
// Description: What every module shares: the SDK handles, checked hooks and native registration.
// Mod Version: 0.2.0
// Credits: RED4ext by WopsS.
// ======================================================================================

#pragma once

#include <Windows.h>
#include <RED4ext/RED4ext.hpp>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <utility>

namespace spudutils
{
constexpr const char* kModVersion = "0.2.0";
#define SPUDUTILS_VERSION_PARTS 0, 2, 0

extern const RED4ext::v1::Sdk* g_sdk;
extern RED4ext::v1::PluginHandle g_handle;

struct HookEntry
{
    const char* name;
    uint8_t* target;
    const uint8_t* prologue; // first bytes the target must have, or null for a DLL export
    size_t prologueSize;
    void* detour;
    void** original;
};

// 0 when the address library does not know the hash.
uintptr_t ResolveByHash(uint32_t aHash);

HookEntry ByExport(const wchar_t* aDll, const char* aName, void* aDetour, void** aOriginal);

template<size_t N>
HookEntry ByHash(const char* aName, uint32_t aHash, const uint8_t (&aPrologue)[N], void* aDetour, void** aOriginal)
{
    return {aName, reinterpret_cast<uint8_t*>(ResolveByHash(aHash)), aPrologue, N, aDetour, aOriginal};
}

#define SPUDUTILS_HOOK(detour, original) reinterpret_cast<void*>(&detour), reinterpret_cast<void**>(&original)

// The hooks of one group depend on each other, so either all of them attach or none do.
bool AttachGroup(const char* aGroup, std::initializer_list<HookEntry> aHooks);

struct Param
{
    const char* type;
    const char* name;
};

// Registers SpudUtils.<aName>, declared as `native func` in r6/scripts/SpudUtils.
template<typename Fn>
void RegisterNative(const char* aFullName, const char* aName, Fn aFn, const char* aReturn,
                    std::initializer_list<Param> aParams = {})
{
    auto* fn = RED4ext::CGlobalFunction::Create(aFullName, aName, aFn);
    fn->flags.isNative = true;
    for (const auto& param : aParams)
    {
        fn->AddParam(param.type, param.name);
    }
    fn->SetReturnType(aReturn);
    RED4ext::CRTTISystem::Get()->RegisterFunction(fn);
}

#define SPUDUTILS_NATIVE(fn, ret, ...) ::spudutils::RegisterNative("SpudUtils." #fn, #fn, &fn, ret, {__VA_ARGS__})
} // namespace spudutils
