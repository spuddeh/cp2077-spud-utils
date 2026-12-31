# Changelog - SpudUtils

## [0.2.0] - 2026-12-31

### Added

- `Waypoint.Track` and `Waypoint.IsAvailable`: a registered map pin becomes the tracked waypoint through the engine's
  queued `SetMappinTracked`. Moved from Map Waypoint Bug Fixes (`MappinSystem.TrackMappinByID`), without its `force`
  argument, which changed nothing on a tracked pin. Resolves on game 2.5 and 2.51, run in game on 2.51.
- Module `SpudUtils.V0_2`, so a redscript mod can guard on 0.2 or newer. `ModuleExists("SpudUtils")` is also true for
  0.1.0, which has no `Waypoint`.

### Changed

- The plugin declares game 2.5 or 2.51, and RED4ext refuses it on any other. Its natives use the SDK's type layouts,
  which only match those two.

## [0.1.0] - 2026-12-31

### Added

- World speed: `WorldSpeed.Follow` and `Release` make ads, neon, holograms, videos, plant wind and traffic follow the
  game's time dilation, from 0 to 10. One request per mod; the speed is read from the engine's own tick.
- `WorldSpeed.IsFollowing`, `Requests`, `Current`, `IsAvailable` and `Missing`.
- `API.Version` and `API.AtLeast`.
- `docs/try-it.md`: CET console lines for testing by hand.
- `docs/`, and `tools/check-api-docs.py`, which fails when a public function is not documented.
