// ======================================================================================
// Mod Name: SpudUtils
// Author: Spuddeh
// Description: World speed: ads, neon, videos, plant wind and traffic follow the game speed.
// Mod Version: 0.1.0
// Credits: RED4ext by WopsS.
// ======================================================================================
//
// Ink layers    carry the game speed in every tick. World layers (ads, signs, world screens) get a scaled
//               tick; HUD and menu layers are untouched.
// SubmitFrame   moves CRenderFrameInfo +0x1AC (material time) and +0x1B0 (SpeedTree wind) by a running
//               offset. The offset is kept when the speed returns to 1, so neither clock jumps.
// Bink          decides from a scaled clock when each video's next frame is due.
// Traffic       turns a speed above 1 into extra steps, because the engine caps it at 1.
//
// With no request held, or at normal speed, every hook passes straight through, except videos already
// taken over, which stay on the scaled clock until they close.

#include "WorldSpeed.hpp"
#include "Plugin.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace spudutils::worldspeed
{
namespace
{
// rend::EngineViewport::SubmitFrame(CRenderFrameInfo&, const CRenderCameraFrameInfo&)
constexpr uint32_t kHashSubmitFrame = 4147716288;
constexpr uint8_t kSubmitFramePrologue[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x4C, 0x89, 0x44, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0x20, 0xF6, 0xFF, 0xFF, 0x48, 0x81, 0xEC, 0xE0, 0x0A, 0x00, 0x00};

constexpr size_t kMaterialTime = 0x1AC;
constexpr size_t kWindTime = 0x1B0;


constexpr float kMaxSpeed = 10.0f;     // the engine's own dilation ceiling
constexpr float kStopped = 0.00001f;   // the engine runs a full stop at 0.000001

// First bytes of each function. They hold no addresses, so they only change when the code does.
constexpr uint8_t kLayerTickPrologue[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20, 0x41, 0x54, 0x41, 0x56};
constexpr uint8_t kFluffTickPrologue[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01, 0x49, 0x8B, 0xD8, 0x48, 0x8B, 0xFA};
constexpr uint8_t kWorldTickPrologue[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x49, 0x8B, 0xD8, 0x48, 0x8B, 0xFA, 0x48, 0x8B, 0xF1};
constexpr uint8_t kTrafficPrologue[] = {0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x60, 0xF3, 0x0F, 0x10, 0x1D};
constexpr uint8_t kVideoSyncPrologue[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x69, 0x30, 0x45, 0x0F, 0xB6, 0xF0};

std::atomic<float> g_gameSpeed{1.0f};
std::atomic<bool> g_following{false};

std::mutex g_requestLock;
std::vector<std::string> g_requests; // one entry per mod

struct Parts
{
    bool screens = false;
    bool materials = false;
    bool videos = false;
    bool traffic = false;
} g_parts; // written once, while the plugin loads

float Rate()
{
    return g_following.load(std::memory_order_relaxed) ? g_gameSpeed.load(std::memory_order_relaxed) : 1.0f;
}

// Touched only by SubmitFrame's thread.
struct Clock
{
    double last = -1.0;
    double offset = 0.0;

    void Apply(void* aFrameInfo, size_t aField, float aRate)
    {
        auto* field = reinterpret_cast<float*>(static_cast<uint8_t*>(aFrameInfo) + aField);
        const double real = *field;
        const double step = real - last;
        if (last >= 0.0 && step > 0.0)
        {
            offset += (aRate - 1.0) * step;
        }
        last = real;
        if (offset != 0.0)
        {
            *field = static_cast<float>(real + offset);
        }
    }
};

Clock g_material;
Clock g_wind;

// Seconds, advanced by SubmitFrame at the set rate. Videos are timed against it.
std::atomic<double> g_scaledSeconds{0.0};

std::atomic<uint64_t> g_layerTicks{0};
std::atomic<uint64_t> g_videoFrames{0};
std::atomic<uint64_t> g_videoSkips{0};
std::atomic<uint64_t> g_trafficSteps{0};

// Touched only by SubmitFrame's thread. One line is logged each time the last request is released.
struct Stats
{
    bool following = false;
    int64_t started = 0;
    uint64_t frames = 0;
    int64_t ticks = 0;
} g_stats;

int64_t Now()
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

double TicksToSeconds(int64_t aTicks)
{
    static const double period = []
    {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        return 1.0 / static_cast<double>(frequency.QuadPart);
    }();
    return static_cast<double>(aTicks) * period;
}

void Report(int64_t aStart)
{
    const bool following = g_following.load(std::memory_order_relaxed);
    if (following)
    {
        if (!g_stats.following)
        {
            g_stats = {true, aStart, 0, 0};
        }
        ++g_stats.frames;
        g_stats.ticks += Now() - aStart;
        return;
    }
    if (!g_stats.following)
    {
        return;
    }
    g_sdk->logger->InfoF(g_handle,
                         "World speed: followed for %.1f s, %llu frames at %.3f us each | layer ticks %llu, video frames %llu, "
                         "skipped %llu, traffic steps %llu",
                         TicksToSeconds(aStart - g_stats.started), g_stats.frames,
                         1e6 * TicksToSeconds(g_stats.ticks) / static_cast<double>(g_stats.frames),
                         g_layerTicks.exchange(0), g_videoFrames.exchange(0), g_videoSkips.exchange(0),
                         g_trafficSteps.exchange(0));
    g_stats = {};
}

using SubmitFrameFn = void (*)(void*, void*, const void*);
SubmitFrameFn g_submitFrame = nullptr;

void SubmitFrameDetour(void* aViewport, void* aFrameInfo, const void* aCamera)
{
    const int64_t start = Now();
    const float rate = Rate();
    g_material.Apply(aFrameInfo, kMaterialTime, rate);
    g_wind.Apply(aFrameInfo, kWindTime, rate);
    static int64_t previous = start;
    g_scaledSeconds.store(g_scaledSeconds.load(std::memory_order_relaxed) + rate * TicksToSeconds(start - previous),
                          std::memory_order_relaxed);
    previous = start;
    Report(start);

    g_submitFrame(aViewport, aFrameInfo, aCamera);
}

// ---- World layers -------------------------------------------------------------------------------

// tick::Info: +0 real seconds, +4 dilation. The layer's jobs keep the pointer after the call returns,
// so copies live in a ring that is reused only many frames later.
struct TickInfo
{
    float dt;
    float dilation;
    uint8_t rest[16];
};
static_assert(sizeof(TickInfo) == 24);

struct UpdateContext
{
    const TickInfo* tick;
    uint8_t rest[24];
};
static_assert(sizeof(UpdateContext) == 32);

TickInfo g_ticks[256];
std::atomic<uint32_t> g_nextTick{0};
thread_local bool t_inWorldLayer = false;

void ReadGameSpeed(const UpdateContext* aContext)
{
    float speed = aContext->tick->dilation;
    speed = std::isfinite(speed) ? std::clamp(speed, 0.0f, kMaxSpeed) : 1.0f;
    g_gameSpeed.store(speed < kStopped ? 0.0f : speed, std::memory_order_relaxed);
}

using LayerTickFn = void (*)(void*, const UpdateContext*, void*);
LayerTickFn g_layerActive = nullptr;
LayerTickFn g_layerPassive = nullptr;
LayerTickFn g_fluffActive = nullptr;
LayerTickFn g_fluffPassive = nullptr;
LayerTickFn g_worldActive = nullptr;
LayerTickFn g_worldPassive = nullptr;

void TickLayer(LayerTickFn aOriginal, void* aLayer, const UpdateContext* aContext, void* aBuilder)
{
    ReadGameSpeed(aContext);
    const float rate = Rate();
    if (!t_inWorldLayer || rate == 1.0f)
    {
        aOriginal(aLayer, aContext, aBuilder);
        return;
    }
    TickInfo& tick = g_ticks[g_nextTick.fetch_add(1, std::memory_order_relaxed) % std::size(g_ticks)];
    tick = *aContext->tick;
    // An animation that already asks for dilation multiplies the two, so it must not get the speed twice.
    tick.dilation = 1.0f;
    tick.dt *= rate;
    UpdateContext context = *aContext;
    context.tick = &tick;
    g_layerTicks.fetch_add(1, std::memory_order_relaxed);
    aOriginal(aLayer, &context, aBuilder);
}

// The world layer's own work (streaming, culling) keeps the real tick; only the shared base gets the scaled one.
void TickWorldLayer(LayerTickFn aOriginal, void* aLayer, const UpdateContext* aContext, void* aBuilder)
{
    t_inWorldLayer = true;
    aOriginal(aLayer, aContext, aBuilder);
    t_inWorldLayer = false;
}

void LayerActive(void* a, const UpdateContext* b, void* c) { TickLayer(g_layerActive, a, b, c); }
void LayerPassive(void* a, const UpdateContext* b, void* c) { TickLayer(g_layerPassive, a, b, c); }
void FluffActive(void* a, const UpdateContext* b, void* c) { TickWorldLayer(g_fluffActive, a, b, c); }
void FluffPassive(void* a, const UpdateContext* b, void* c) { TickWorldLayer(g_fluffPassive, a, b, c); }
void WorldActive(void* a, const UpdateContext* b, void* c) { TickWorldLayer(g_worldActive, a, b, c); }
void WorldPassive(void* a, const UpdateContext* b, void* c) { TickWorldLayer(g_worldPassive, a, b, c); }

// ---- Bink videos --------------------------------------------------------------------------------

struct Bink
{
    uint8_t pad00[8];
    uint32_t frames;        // 08
    uint32_t frameNum;      // 0C
    uint8_t pad10[4];
    uint32_t frameRate;     // 14
    uint32_t frameRateDiv;  // 18
    uint8_t pad1C[0x2C];
    uint32_t closing;       // 48
    uint8_t pad4C[0xD0];
    uint32_t paused;        // 11C
};
static_assert(offsetof(Bink, frameRate) == 0x14 && offsetof(Bink, closing) == 0x48 && offsetof(Bink, paused) == 0x11C);

constexpr double kMaxFramesBehind = 8.0;

std::mutex g_videoLock;
std::unordered_map<const Bink*, double> g_videoNext; // scaled second the next frame is due

using BinkWaitFn = int32_t (*)(Bink*);
using BinkNextFrameFn = void (*)(Bink*);
using VideoSyncFn = void (*)(void*, float, bool);
BinkWaitFn g_binkWait = nullptr;
BinkWaitFn g_binkShouldSkip = nullptr;
BinkNextFrameFn g_binkNextFrame = nullptr;
BinkNextFrameFn g_binkClose = nullptr;
VideoSyncFn g_videoSync = nullptr;

double FramePeriod(const Bink* aBink)
{
    return aBink->frameRate && aBink->frameRateDiv ? static_cast<double>(aBink->frameRateDiv) / aBink->frameRate
                                                   : 1.0 / 30.0;
}

int32_t BinkWaitDetour(Bink* aBink)
{
    const int32_t wait = g_binkWait(aBink);
    if (!aBink || aBink->closing)
    {
        return wait;
    }
    const double now = g_scaledSeconds.load(std::memory_order_relaxed);
    std::scoped_lock lock(g_videoLock);
    auto it = g_videoNext.find(aBink);
    if (it == g_videoNext.end())
    {
        if (Rate() == 1.0f)
        {
            return wait;
        }
        it = g_videoNext.emplace(aBink, now + FramePeriod(aBink)).first;
    }
    if (aBink->paused)
    {
        it->second = now + FramePeriod(aBink);
        return wait;
    }
    it->second = (std::max)(it->second, now - kMaxFramesBehind * FramePeriod(aBink));
    return now >= it->second ? 0 : 1;
}

int32_t BinkShouldSkipDetour(Bink* aBink)
{
    if (aBink)
    {
        std::scoped_lock lock(g_videoLock);
        if (const auto it = g_videoNext.find(aBink); it != g_videoNext.end())
        {
            const bool late = g_scaledSeconds.load(std::memory_order_relaxed) >= it->second + FramePeriod(aBink);
            const bool skip = late && !aBink->paused && aBink->frameNum + 2 < aBink->frames;
            g_videoSkips.fetch_add(skip, std::memory_order_relaxed);
            return skip;
        }
    }
    return g_binkShouldSkip(aBink);
}

void BinkNextFrameDetour(Bink* aBink)
{
    if (aBink)
    {
        std::scoped_lock lock(g_videoLock);
        if (const auto it = g_videoNext.find(aBink); it != g_videoNext.end())
        {
            it->second += FramePeriod(aBink);
            g_videoFrames.fetch_add(1, std::memory_order_relaxed);
        }
    }
    g_binkNextFrame(aBink);
}

void BinkCloseDetour(Bink* aBink)
{
    {
        std::scoped_lock lock(g_videoLock);
        g_videoNext.erase(aBink);
    }
    g_binkClose(aBink);
}

// Pulls a video to an outside real-time clock such as its sound, which would undo the scaled one.
void VideoSyncDetour(void* aVideo, float aSeconds, bool aAllowBackwards)
{
    if (Rate() == 1.0f)
    {
        g_videoSync(aVideo, aSeconds, aAllowBackwards);
    }
}

// ---- Traffic ------------------------------------------------------------------------------------

constexpr size_t kTrafficSkippingTime = 328; // byte, set while the game skips time
constexpr float kTrafficStep = 1.0f / 30.0f;

using TrafficFn = void (*)(void*, float, float, void*, const void*);
TrafficFn g_traffic = nullptr;

void TrafficDetour(void* aSystem, float aDt, float aDilation, void* aBuilder, const void* aFilter)
{
    const bool skipping = static_cast<const uint8_t*>(aSystem)[kTrafficSkippingTime] != 0;
    if (!g_following.load(std::memory_order_relaxed) || aDilation <= 1.0f || skipping)
    {
        g_traffic(aSystem, aDt, aDilation, aBuilder, aFilter);
        return;
    }
    const float total = aDt * aDilation;
    const int steps = std::clamp(static_cast<int>(std::ceil(total / kTrafficStep)), 1, 16);
    for (int i = 0; i < steps; ++i)
    {
        g_traffic(aSystem, total / static_cast<float>(steps), 1.0f, aBuilder, aFilter);
    }
    g_trafficSteps.fetch_add(steps, std::memory_order_relaxed);
}

// ---- Requests -----------------------------------------------------------------------------------

// Mods are named by String: a CName made from a Lua string carries no text to show again.
std::string ReadMod(RED4ext::CStackFrame* aFrame)
{
    RED4ext::CString mod;
    RED4ext::GetParameter(aFrame, &mod);
    ++aFrame->code;
    return mod.c_str();
}

void SpudUtils_WorldSpeedFollow(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut,
                                const RED4ext::rtti::IType*)
{
    const std::string mod = ReadMod(aFrame);

    const bool held = !mod.empty() && (g_parts.screens || g_parts.traffic);
    if (held)
    {
        std::scoped_lock lock(g_requestLock);
        if (std::find(g_requests.begin(), g_requests.end(), mod) == g_requests.end())
        {
            g_requests.push_back(mod);
            g_following.store(true, std::memory_order_relaxed);
            g_sdk->logger->InfoF(g_handle, "World speed: %s asked, %zu held", mod.c_str(), g_requests.size());
        }
    }
    if (aOut)
    {
        *aOut = held;
    }
}

void SpudUtils_WorldSpeedRelease(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut,
                                 const RED4ext::rtti::IType*)
{
    const std::string mod = ReadMod(aFrame);

    bool released = false;
    {
        std::scoped_lock lock(g_requestLock);
        released = std::erase(g_requests, mod) != 0;
        if (released)
        {
            g_following.store(!g_requests.empty(), std::memory_order_relaxed);
            g_sdk->logger->InfoF(g_handle, "World speed: %s released, %zu held", mod.c_str(), g_requests.size());
        }
    }
    if (aOut)
    {
        *aOut = released;
    }
}

void SpudUtils_WorldSpeedRequestCount(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, int32_t* aOut,
                                      const RED4ext::rtti::IType*)
{
    ++aFrame->code;
    if (aOut)
    {
        std::scoped_lock lock(g_requestLock);
        *aOut = static_cast<int32_t>(g_requests.size());
    }
}

void SpudUtils_WorldSpeedRequest(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, RED4ext::CString* aOut,
                                 const RED4ext::rtti::IType*)
{
    int32_t index = -1;
    RED4ext::GetParameter(aFrame, &index);
    ++aFrame->code;
    if (aOut)
    {
        std::scoped_lock lock(g_requestLock);
        const bool known = index >= 0 && static_cast<size_t>(index) < g_requests.size();
        *aOut = RED4ext::CString(known ? g_requests[index].c_str() : "");
    }
}

// In the order of the names in WorldSpeed.Missing().
void SpudUtils_WorldSpeedPart(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut,
                              const RED4ext::rtti::IType*)
{
    int32_t part = -1;
    RED4ext::GetParameter(aFrame, &part);
    ++aFrame->code;
    if (aOut)
    {
        const bool parts[] = {g_parts.screens, g_parts.materials, g_parts.videos, g_parts.traffic};
        *aOut = part >= 0 && static_cast<size_t>(part) < std::size(parts) && parts[part];
    }
}

void SpudUtils_WorldSpeedCurrent(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, float* aOut,
                                 const RED4ext::rtti::IType*)
{
    ++aFrame->code;
    if (aOut)
    {
        *aOut = g_gameSpeed.load(std::memory_order_relaxed);
    }
}
} // namespace

// The layers supply the game speed and SubmitFrame the scaled clock, so the parts after them need both.
void Attach()
{
    g_parts.screens = AttachGroup(
        "Screens",
        {ByHash("Layer::ActiveTick", 616175466, kLayerTickPrologue, SPUDUTILS_HOOK(LayerActive, g_layerActive)),
         ByHash("Layer::PassiveTick", 1174018025, kLayerTickPrologue, SPUDUTILS_HOOK(LayerPassive, g_layerPassive)),
         ByHash("WorldFluffLayer::ActiveTick", 1099176805, kFluffTickPrologue, SPUDUTILS_HOOK(FluffActive, g_fluffActive)),
         ByHash("WorldFluffLayer::PassiveTick", 1740250084, kFluffTickPrologue, SPUDUTILS_HOOK(FluffPassive, g_fluffPassive)),
         ByHash("WorldLayer::ActiveTick", 2960529778, kWorldTickPrologue, SPUDUTILS_HOOK(WorldActive, g_worldActive)),
         ByHash("WorldLayer::PassiveTick", 3559987697, kWorldTickPrologue, SPUDUTILS_HOOK(WorldPassive, g_worldPassive))});
    g_parts.materials = g_parts.screens &&
        AttachGroup("Materials", {ByHash("EngineViewport::SubmitFrame", kHashSubmitFrame, kSubmitFramePrologue,
                                         SPUDUTILS_HOOK(SubmitFrameDetour, g_submitFrame))});
    g_parts.videos = g_parts.materials &&
        AttachGroup("Videos",
                    {ByExport(L"bink2w64.dll", "BinkWait", SPUDUTILS_HOOK(BinkWaitDetour, g_binkWait)),
                     ByExport(L"bink2w64.dll", "BinkShouldSkip", SPUDUTILS_HOOK(BinkShouldSkipDetour, g_binkShouldSkip)),
                     ByExport(L"bink2w64.dll", "BinkNextFrame", SPUDUTILS_HOOK(BinkNextFrameDetour, g_binkNextFrame)),
                     ByExport(L"bink2w64.dll", "BinkClose", SPUDUTILS_HOOK(BinkCloseDetour, g_binkClose)),
                     ByHash("KeepInSyncWithExternal", 4100264603, kVideoSyncPrologue, SPUDUTILS_HOOK(VideoSyncDetour, g_videoSync))});
    g_parts.traffic =
        AttachGroup("Traffic", {ByHash("TrafficMovementSystem::UpdateExtended", 3927585295, kTrafficPrologue,
                                       SPUDUTILS_HOOK(TrafficDetour, g_traffic))});
}

void RegisterNatives()
{
    SPUDUTILS_NATIVE(SpudUtils_WorldSpeedFollow, "Bool", {"String", "mod"});
    SPUDUTILS_NATIVE(SpudUtils_WorldSpeedRelease, "Bool", {"String", "mod"});
    SPUDUTILS_NATIVE(SpudUtils_WorldSpeedRequestCount, "Int32");
    SPUDUTILS_NATIVE(SpudUtils_WorldSpeedRequest, "String", {"Int32", "index"});
    SPUDUTILS_NATIVE(SpudUtils_WorldSpeedPart, "Bool", {"Int32", "part"});
    SPUDUTILS_NATIVE(SpudUtils_WorldSpeedCurrent, "Float");
}
} // namespace spudutils::worldspeed
