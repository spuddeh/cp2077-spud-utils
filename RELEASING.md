# Releasing

[`.github/workflows/release.yml`](.github/workflows/release.yml), driven by [`release-manifest.json`](release-manifest.json),
zips `red4ext` and `r6` and attaches the zip to the GitHub Release. The mod has no Nexus page, so the workflow skips Nexus.

## Before a release

1. Set the version in every place that names it:
   - `plugin/src/Main.cpp`: the `Mod Version:` header and `RED4EXT_V1_SEMVER`
   - `plugin/src/Plugin.hpp`: the header, `kModVersion` and `SPUDUTILS_VERSION_PARTS`
   - the `Mod Version:` header of the other plugin files and every `.reds` file
   - `@changelog.md`, `nexus_changelog.md` and `currentVersion` in `release-manifest.json`
   - the zip name and the expected output in `docs/try-it.md`
2. Run `pwsh -File plugin/build.ps1`. CI does not build the DLL, so the committed one is what ships.
3. Run `python tools/check-api-docs.py`.
4. Commit the DLL together with `symbols/<version>/`.

## Release

Create a GitHub Release tagged `spudutils-v<version>`. The body is plain lines, one per change.

## First Nexus upload

Upload the zip from the GitHub Release by hand. Then set the repository variable `NEXUS_FILE_ID_SPUDUTILS` to the
**File ID** from the mod page's Files tab, set the secret `NEXUSMODS_API_KEY`, and add `nexus_mod_id` to the manifest.
