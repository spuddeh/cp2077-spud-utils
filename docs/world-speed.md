# World speed

The game's own slow motion leaves parts of the world at normal speed: ads, neon, holograms, videos and the wind in
plants. Traffic slows down, but never goes faster than normal. While a mod asks, SpudUtils makes all of them follow the
game speed.

The class is `WorldSpeed`, in CET `SpudUtils_WorldSpeed`.

## Quick start

Set the game speed with the game's own time system, as you would without SpudUtils. Then ask the world to follow it.

In CET (Lua):

```lua
local reason = CName.new("MyMod")

-- Start: a tenth of normal speed
Game.GetTimeSystem():SetTimeDilation(reason, 0.1)
SpudUtils_WorldSpeed.Follow("MyMod")

-- Stop
Game.GetTimeSystem():UnsetTimeDilation(reason)
SpudUtils_WorldSpeed.Release("MyMod")
```

In redscript:

```swift
import SpudUtils.*

func MyMod_StartSlowMotion(game: GameInstance) -> Void {
  GameInstance.GetTimeSystem(game).SetTimeDilation(n"MyMod", 0.1);
  WorldSpeed.Follow("MyMod");
}

func MyMod_StopSlowMotion(game: GameInstance) -> Void {
  GameInstance.GetTimeSystem(game).UnsetTimeDilation(n"MyMod");
  WorldSpeed.Release("MyMod");
}
```

## Rules

1. **SpudUtils never sets the game speed.** It follows the speed the game is running at, whoever set it. While your
   request is held, that includes Sandevistan, Kerenzikov and other mods.
2. **One request per mod.** Name it after your mod. Calling `Follow` again with the same name changes nothing, and one
   `Release` ends it.
3. **The world follows while any mod holds a request.** Your `Release` does not end another mod's.
4. **A request lasts until it is released or the game closes.** Loading a save does not end it. At normal speed a held
   request changes nothing.
5. **The range is 0 to 10**, the engine's own limit. 0 is a full stop.

## Functions

### `WorldSpeed.Follow(mod: String) -> Bool`

Makes the world follow the game speed until this mod calls `Release`.

- **`mod`**: your mod's name. Capitals count: `MyMod` and `mymod` are two mods.
- **Returns** true when the request is held, including when it already was. False when `mod` is empty, or when neither
  `Screens` nor `Traffic` works on the running game version.

### `WorldSpeed.Release(mod: String) -> Bool`

Ends this mod's request.

- **`mod`**: the name given to `Follow`.
- **Returns** false when that mod held no request.

### `WorldSpeed.IsFollowing() -> Bool`

True while any mod holds a request.

### `WorldSpeed.Requests() -> array<String>`

The mods holding a request, oldest first. Empty when there are none.

### `WorldSpeed.Current() -> Float`

The speed the game is running at: every active time dilation multiplied together, from 0 to 10. 1 is normal. It works
with no request held, and it is always 1 when `Screens` is missing.

### `WorldSpeed.IsAvailable() -> Bool`

True when every part works on the running game version. When it is false, `Missing` names the parts that do not.

### `WorldSpeed.Missing() -> array<String>`

The parts that do not work on the running game version. Empty when all of them do.

| Name | What stays at the game's own behaviour |
| --- | --- |
| `Screens` | Animated ads, street signs and world screens |
| `Materials` | Neon, holograms, animated signs and plant wind |
| `Videos` | Video ads, television and arcade screens |
| `Traffic` | Traffic above normal speed |

`Materials` needs `Screens`, and `Videos` needs both, so a missing part can take others with it.

## What to expect

- **Sound is not changed.** Ads, voices and music keep the game's own behaviour.
- **Every video follows**, including videos on the HUD and in menus.
- **Screen effects follow too**: glitch and scan effects run on the same clock as neon.
- **People, physics, rain, fire and water** already follow the game speed without SpudUtils.
- **Hologram flicker is random every frame**, so it looks as busy in slow motion as at normal speed. It stops at 0.
- **Game version:** 2.51. On any other version the functions still exist, and `Missing` lists what does not work.

## Log

`red4ext/logs/spudutils-*.log` has a line for each request and release, with the mod's name. When the last request is
released it adds how long the world followed and what that cost per frame.
