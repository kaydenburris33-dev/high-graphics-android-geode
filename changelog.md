# Changelog

## v1.2.4
- **Fixed switching between Auto / Low / Medium / High:** all four settings now work.
  - **Auto (0) was broken:** cocos `TextureQuality` has no Auto - only Low=1, Medium=2, High=3. VideoOptionsLayer passes Auto (0) straight to `updateContentScale`, and the original did nothing with 0, so Auto stuck on whatever quality was set before it. Auto now resolves to Medium on mobile, like vanilla GD.
  - **Search order was sticky:** once High set it to `uhd`-first, Low/Medium kept loading `-uhd` textures at 1x/2x scale. Now `CCDirector::updateContentScale` sets the search order for every quality after calling the original: High `uhd, hd, ""`, Medium `hd, ""`, Low `""`.
  - **LoadingLayer ignored Low/Medium/Auto on startup:** it only called `updateContentScale` when the `-uhd` folder was complete. Now it always applies the saved quality on startup; only High needs the `-uhd` pack, and if High is saved but the pack is missing / partial it falls back to Medium instead of loading broken textures.
- **Version bump:** `mod.json` and `CMakeLists.txt` both now say 1.2.4.

## v1.2.3
- **Fixed jumbled / white textures on High:** `CCDirector::updateContentScale` was returning early for High, skipping the original method that purges the old texture cache and reloads sprite frames. That left -hd frames cached at 2x while the scale was forced to 4.0f, so menus, buttons and the Video Options popup rendered jumbled, oversized and white. Now it sets the `-uhd` search order first, calls the original, then forces the 4.0f scale - the same pattern as the original Weebify mod.
- **Fixed 2.2091 completeness check:** `LoadingLayer` used `m_num[version]`, which has no 2.2091 entry, so it inserted 0 and always passed - even for an empty / partial -uhd folder. Now it requires a non-empty folder, and only applies the known-file-count check for versions that have one.
- **Version bump:** `mod.json` and `CMakeLists.txt` both now say 1.2.3 (they disagreed before: 1.2.1 vs 1.2.2).

## v1.2.2
- **Fixed `-uhd` Texture Scaling:** Forced `CCDirector` to apply the `4.0f` content scale factor in **High** graphics so `-uhd` texture packs render at full size instead of shrinking to half scale (`2.0f`).
- **Clean Spritesheet Loading:** Kept `-uhd` spritesheet resolution clean so UI boxes and buttons render sharply without `.plist` coordinate mismatches.
- **Stable Geode v6 Build:** Pinned the SDK and bindings to `v6.0.0` so builds compile reliably on `Android64`.
- **Texture Loader Setup Tip:** If you use a partial `-uhd` texture pack (such as an icon/UI-only pack), place a full vanilla `2.2091` `-uhd` base pack below it in **Texture Loader** so default grounds and backgrounds fill in cleanly.

## v1.2.1
- **Geometry Dash `2.2091` & Geode `v6` Port:** Updated `mod.json`, `CMakeLists.txt`, and GitHub Actions workflow to build natively for Geode `v6` (`Android64`).
- **Crash Fix:** Removed the outdated `archive.org` High Textures download popup on the main menu so `-uhd` texture packs can be loaded directly through **Texture Loader** without crashing.
