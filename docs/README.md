# SpudUtils API

SpudUtils is a library: it does nothing until another mod calls it. Every public function is documented here, with
what it takes, what it returns and what happens when it fails.

| Page | What it gives your mod |
| --- | --- |
| [World speed](world-speed.md) | Ads, neon, videos, plant wind and traffic follow slow motion, a full stop and speed-up |
| [Waypoint](waypoint.md) | A map pin your mod sets becomes the tracked waypoint, with its GPS route |
| [Try it](try-it.md) | Lines to paste into the CET console, to see it work without writing a mod |
| [API](#api) | Which version of SpudUtils is installed |

**The functions on these pages are the promise.** Functions whose names start with `SpudUtils_` are internal and can
change in any release.

## Require SpudUtils

List SpudUtils as a requirement on your mod's page. Never copy its files into your own download: two copies of a
script stop every redscript mod in the game from loading.

In redscript:

```swift
import SpudUtils.*
```

In CET (Lua):

Each class is a global named `SpudUtils_` and then the class name. Read it in `onInit` or later.

```lua
local WorldSpeed = SpudUtils_WorldSpeed
```

## Use SpudUtils only when it is installed

In redscript, guard on `SpudUtils.V0_2`, which exists in version 0.2.0 and every later one. Do not guard on
`SpudUtils` alone: version 0.1.0 has it too, without `Waypoint`, and a call to a class that is missing stops every
redscript mod in the game from loading.

```swift
@if(ModuleExists("SpudUtils.V0_2"))
import SpudUtils.*

@if(ModuleExists("SpudUtils.V0_2"))
func MyMod_FollowSpeed() -> Bool { return WorldSpeed.Follow("MyMod"); }

@if(!ModuleExists("SpudUtils.V0_2"))
func MyMod_FollowSpeed() -> Bool { return false; }
```

In CET (Lua):

```lua
if SpudUtils_WorldSpeed then
  SpudUtils_WorldSpeed.Follow("MyMod")
end
```

## Game versions

SpudUtils loads on game version 2.5 and 2.51. On any other version RED4ext refuses it.

| Module | 2.5 | 2.51 |
| --- | --- | --- |
| `WorldSpeed` | Not available, `Missing` lists every part | Yes |
| `Waypoint` | Yes | Yes |

## API

The class `API`, in CET `SpudUtils_API`.

### `API.Version() -> String`

The installed version, such as `"0.2.0"`.

### `API.AtLeast(major: Int32, minor: Int32, patch: Int32) -> Bool`

True when the installed version is this one or newer. The numbers compare in order, so 1.0.0 is newer than 0.9.9.

```lua
if not SpudUtils_API.AtLeast(0, 1, 0) then
  print("MyMod needs SpudUtils 0.1.0 or newer")
end
```
