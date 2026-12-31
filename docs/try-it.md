# Try it from the CET console

SpudUtils does nothing until a mod calls it. These commands call it by hand, so you can see what it does.

## Before you start

You need game version 2.51 and these mods:

- [RED4ext](https://www.nexusmods.com/cyberpunk2077/mods/2380)
- [redscript](https://www.nexusmods.com/cyberpunk2077/mods/1511)
- [Cyber Engine Tweaks](https://www.nexusmods.com/cyberpunk2077/mods/107), for the console
- SpudUtils: `SpudUtils_v0.2.0.zip` from the [releases page](https://github.com/spuddeh/cp2077-spud-utils/releases).
  Install it with your mod manager, or extract it into the game folder.

Load a save, open the CET overlay and go to the **Console** tab. Paste one line at a time and press Enter.

## 1. Check that it is installed

```lua
print(SpudUtils_API.Version(), SpudUtils_WorldSpeed.IsAvailable())
```

It prints `0.2.0` and `true`. If it prints `false`, this line names the parts that do not work on your game:

```lua
print(table.concat(SpudUtils_WorldSpeed.Missing(), ", "))
```

## 2. Change the speed

Stand where you can see animated ads, neon, arcade machines or trees. For speed-up, stand beside a busy road.

Slow motion, a tenth of normal speed:

```lua
Game.GetTimeSystem():SetTimeDilation(CName.new("SpudTest"), 0.1); SpudUtils_WorldSpeed.Follow("SpudTest")
```

Half speed:

```lua
Game.GetTimeSystem():SetTimeDilation(CName.new("SpudTest"), 0.5); SpudUtils_WorldSpeed.Follow("SpudTest")
```

Full stop. V stops too, and the console still works:

```lua
Game.GetTimeSystem():SetTimeDilation(CName.new("SpudTest"), 0); SpudUtils_WorldSpeed.Follow("SpudTest")
```

Three times normal speed:

```lua
Game.GetTimeSystem():SetTimeDilation(CName.new("SpudTest"), 3); SpudUtils_WorldSpeed.Follow("SpudTest")
```

Ten times normal speed, the most the game allows:

```lua
Game.GetTimeSystem():SetTimeDilation(CName.new("SpudTest"), 10); SpudUtils_WorldSpeed.Follow("SpudTest")
```

## 3. See the difference SpudUtils makes

While the speed is changed, switch SpudUtils off. The game stays slow or fast, but ads, neon, videos and plants go back
to normal speed, and traffic goes no faster than normal:

```lua
SpudUtils_WorldSpeed.Release("SpudTest")
```

Switch it on again:

```lua
SpudUtils_WorldSpeed.Follow("SpudTest")
```

## 4. Put everything back

```lua
Game.GetTimeSystem():UnsetTimeDilation(CName.new("SpudTest")); SpudUtils_WorldSpeed.Release("SpudTest")
```

## 5. Track a map pin

This puts a waypoint 300 metres from V and tracks it. The GPS route appears on the minimap without opening the map:

```lua
local p = GetPlayer():GetWorldPosition(); local d = MappinData.new(); d.mappinType = TweakDBID.new("Mappins.DefaultStaticMappin"); d.variant = gamedataMappinVariant.CustomPositionVariant; d.visibleThroughWalls = true; print(SpudUtils_Waypoint.Track(Game.GetMappinSystem():RegisterMappin(d, Vector4.new(p.x + 300, p.y, p.z, 1))))
```

Remove it:

```lua
local m = Game.GetMappinSystem(); local id = m:GetManuallyTrackedMappinID(); m:UntrackMappin(); m:UnregisterMappin(id)
```

Without [Map Waypoint Bug Fixes](https://www.nexusmods.com/cyberpunk2077/mods/32175) its marker can stay on screen. That is a bug in the unmodded game.

## Other useful lines

The speed the game is running at:

```lua
print(SpudUtils_WorldSpeed.Current())
```

The mods holding a request:

```lua
print(table.concat(SpudUtils_WorldSpeed.Requests(), ", "))
```

## What is normal

- **Sound does not change with SpudUtils.** It keeps the game's own behaviour.
- **People, rain, fire and water** follow the game speed with SpudUtils on or off.
- **Holograms flicker** as much in slow motion as at normal speed. They stop at a full stop.

## Report a problem

Open an [issue](https://github.com/spuddeh/cp2077-spud-utils/issues) with:

- what you saw, where you were, and the line you pasted
- the newest `spudutils-*.log` from `red4ext/logs`. With Mod Organizer 2 it is in the overwrite folder.
- for a crash, the newest `red4ext-*.log` from the same folder
