# Changelog

## v1.2.2
- **Fixed `-uhd` Texture Scaling:** Forced `CCDirector` to apply the `4.0f` content scale factor in **High** graphics so `-uhd` texture packs render at full size instead of shrinking to half scale (`2.0f`).
- **Clean Spritesheet Loading:** Kept `-uhd` spritesheet resolution clean so UI boxes and buttons render sharply without `.plist` coordinate mismatches.
- **Stable Geode v6 Build:** Pinned the SDK and bindings to `v6.0.0` so builds compile reliably on `Android64`.
- **Texture Loader Setup Tip:** If you use a partial `-uhd` texture pack (such as an icon/UI-only pack), place a full vanilla `2.2091` `-uhd` base pack below it in **Texture Loader** so default grounds and backgrounds fill in cleanly.

## v1.2.1
- **Geometry Dash `2.2091` & Geode `v6` Port:** Updated `mod.json`, `CMakeLists.txt`, and GitHub Actions workflow to build natively for Geode `v6` (`Android64`).
- **Crash Fix:** Removed the outdated `archive.org` High Textures download popup on the main menu so `-uhd` texture packs can be loaded directly through **Texture Loader** without crashing.
