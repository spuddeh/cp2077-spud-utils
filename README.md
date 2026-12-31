# SpudUtils

A shared library for Cyberpunk 2077 mods. It does nothing on its own: other mods call it, from redscript or CET.

## What it does

- **World speed:** ads, neon, holograms, videos, plant wind and traffic follow slow motion, a full stop and speed-up.
  The unmodded game leaves them at normal speed.
- **Waypoint:** a map pin a mod sets becomes the tracked waypoint, with its GPS route, without the world map being opened.

## Download

Get the zip from the [releases page](https://github.com/spuddeh/cp2077-spud-utils/releases), and install it with your mod
manager or extract it into the game folder.

## Try it

[Try it from the CET console](docs/try-it.md) has lines to paste for slow motion, a full stop and speed-up.

## API

Every function is documented in [docs](docs/README.md).

## Requirements

- Cyberpunk 2077, game version 2.51. On 2.5 only the waypoint part works.
- [RED4ext](https://www.nexusmods.com/cyberpunk2077/mods/2380)
- [redscript](https://www.nexusmods.com/cyberpunk2077/mods/1511)

## Building

`pwsh -File plugin/build.ps1` builds the plugin and keeps the DLL and its PDB in `symbols/`.
`python tools/check-api-docs.py` fails when a public function is missing from the docs.

## Credits

- WopsS for RED4ext
- CyanideX for the idea

## License

Licensed under the [MIT License](LICENSE). Use, change and share this mod and its source,
including in your own mods. Keep the licence notice with any copy.

## Disclaimer

This mod was developed with the assistance of an LLM. All in-game testing and code validation was performed by a human. No rogue AIs were permitted through the Blackwall.
