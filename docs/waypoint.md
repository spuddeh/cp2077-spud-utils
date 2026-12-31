# Waypoint

The game gives scripts no way to track a map pin, so a pin a mod sets shows no GPS route until the player opens the world
map. `Waypoint.Track` makes a pin the tracked waypoint straight away, with its route on the minimap, and autodrive can
drive to it.

The class is `Waypoint`, in CET `SpudUtils_Waypoint`.

## Quick start

Register the pin with the game's own mappin system, then track it. Both can go in the same call.

In CET (Lua):

```lua
local data = MappinData.new()
data.mappinType = TweakDBID.new("Mappins.DefaultStaticMappin")
data.variant = gamedataMappinVariant.CustomPositionVariant
data.visibleThroughWalls = true

local id = Game.GetMappinSystem():RegisterMappin(data, Vector4.new(-1449.0, 1221.0, 23.0, 1.0))
SpudUtils_Waypoint.Track(id)
```

In redscript:

```swift
import SpudUtils.*

func MyMod_SetPin(game: GameInstance, position: Vector4) -> NewMappinID {
  let data: MappinData;
  data.mappinType = t"Mappins.DefaultStaticMappin";
  data.variant = gamedataMappinVariant.CustomPositionVariant;
  data.visibleThroughWalls = true;

  let id = GameInstance.GetMappinSystem(game).RegisterMappin(data, position);
  Waypoint.Track(id);
  return id;
}
```

## Rules

1. **One waypoint is tracked at a time.** Tracking a pin replaces the player's own waypoint, or another mod's.
2. **Call `Track` once the game is running.** While a save loads, the save's own waypoint is restored last and replaces
   any pin tracked during the load.
3. **A save keeps the pin and its tracking.** A pin tracked before saving needs no call after loading. Keep its id if you
   need to remove it later, because the save does not keep the pin's caption.

## Functions

### `Waypoint.Track(id: NewMappinID) -> Bool`

Makes a registered map pin the tracked waypoint, with its GPS route.

- **`id`**: what `RegisterMappin` returned.
- **Returns** true when the game took the request. The game tracks the pin a moment later. False when `id` is empty, or
  when `IsAvailable` is false. An id that belongs to no pin still returns true.

### `Waypoint.IsAvailable() -> Bool`

True when `Track` works on the running game version.

## Stop tracking

Use the game's own `UntrackMappin`. It clears whatever is tracked, so check that it is your pin first:

```lua
local mappins = Game.GetMappinSystem()
if mappins:GetManuallyTrackedMappinID().value == id.value then
  mappins:UntrackMappin()
end
mappins:UnregisterMappin(id)
```

## Marker left on screen

In the unmodded game, a waypoint's marker can stay on the HUD and minimap after the waypoint is gone.
[Map Waypoint Bug Fixes](https://www.nexusmods.com/cyberpunk2077/mods/32175) fixes that, for pins set by mods too.

## Coming from Map Waypoint Bug Fixes

Map Waypoint Bug Fixes 1.2.0 and 1.2.1 have the same call under another name.

| Map Waypoint Bug Fixes | SpudUtils |
| --- | --- |
| `MappinSystem.TrackMappinByID(id)` | `Waypoint.Track(id)` |
| `ModuleExists("MapWaypointBugFixes.Tracking")` | `ModuleExists("SpudUtils.V0_2")` |
| `MapWaypointBugFixes_Version() >= 10200` | `SpudUtils_Waypoint` is not `nil` |

Both mods can be installed together.
