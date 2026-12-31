# SpudUtils API

SpudUtils is a library: it does nothing until another mod calls it. Every public function is documented here, with
what it takes, what it returns and what happens when it fails.

| Page | What it gives your mod |
| --- | --- |
| [World speed](world-speed.md) | Ads, neon, videos, plant wind and traffic follow slow motion, a full stop and speed-up |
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

A Lua string works anywhere a function asks for a `CName`. Read a returned `CName` as text through `.value`.

## Use SpudUtils only when it is installed

In redscript:

```swift
@if(ModuleExists("SpudUtils"))
import SpudUtils.*

@if(ModuleExists("SpudUtils"))
func MyMod_FollowSpeed() -> Bool { return WorldSpeed.Follow(n"MyMod"); }

@if(!ModuleExists("SpudUtils"))
func MyMod_FollowSpeed() -> Bool { return false; }
```

In CET (Lua):

```lua
if SpudUtils_WorldSpeed then
  SpudUtils_WorldSpeed.Follow("MyMod")
end
```

## API

The class `API`, in CET `SpudUtils_API`.

### `API.Version() -> String`

The installed version, such as `"0.1.0"`.

### `API.AtLeast(major: Int32, minor: Int32, patch: Int32) -> Bool`

True when the installed version is this one or newer. The numbers compare in order, so 1.0.0 is newer than 0.9.9.

```lua
if not SpudUtils_API.AtLeast(0, 1, 0) then
  print("MyMod needs SpudUtils 0.1.0 or newer")
end
```
