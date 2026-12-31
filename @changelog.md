# Changelog - SpudUtils

## [0.1.0] - Unreleased

### Added

- World speed: `WorldSpeed.Follow` and `Release` make ads, neon, holograms, videos, plant wind and traffic follow the
  game's time dilation, from 0 to 10. One request per mod; the speed is read from the engine's own tick.
- `WorldSpeed.IsFollowing`, `Requests`, `Current`, `IsAvailable` and `Missing`.
- `API.Version` and `API.AtLeast`.
- `docs/`, and `tools/check-api-docs.py`, which fails when a public function is not documented.
