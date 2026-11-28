
# Changelog
# Changelog

## v1.2.2
- **Fixed `-uhd` Texture Scaling:** Forced `CCDirector` to apply the proper `4.0f` content scale factor when **High** graphics is selected, fixing the bug where fan-made `-uhd` texture packs shrank to half size (`2.0f`).
- **Texture Loader Tip:** If you use a partial `-uhd` texture pack (such as an icon-only pack), place a full vanilla `2.2091` `-uhd` texture pack below it in **Texture Loader** so unmodded UI buttons don't fall back to `-hd` (`2.0x`) size.

## v1.2.1
- **Geometry Dash `2.2091` & Geode `v6` Port:** Updated `mod.json`, `CMakeLists.txt`, and GitHub Actions workflow to build natively for Geode `v6` (`Android64`).
- **Crash Fix:** Removed the outdated `archive.org` High Textures download popup on the main menu so `-uhd` texture packs can be loaded directly through **Texture Loader** without crashing.
