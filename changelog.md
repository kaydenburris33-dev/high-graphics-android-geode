# Changelog

## v2.0.10
- **Fixed v2.0.9 making things worse (tiny icons):** the texture fallback checked whether a -uhd file exists by comparing fullPathForFilename's result to the request - but that function returns an absolute path unchanged, so every -uhd texture loaded through an absolute path (every sheet Texture Loader loads, and every icon) was wrongly treated as missing and swapped for its -hd version. The pack's -uhd art never showed and sheet sprites sampled the wrong texture. The check now really tests whether the file is there, so a -uhd file that exists is used, and only a genuinely missing one falls back to -hd. Also fixed the fill's format-3 rect: it now uses the plist's textureRect itself instead of rebuilding it from spriteSize, which swapped width/height for rotated sprites.

## v2.0.9
- **Icons fixed on High:** icons load through the texture cache (GameManager::loadIcon), not through sprite files, so the earlier fallbacks never reached them - that is why icon-kit icons stayed grey / blank. A missing -uhd icon texture now falls back to its -hd version, and the sprite is doubled so it renders at the right size on High. This covers every pack's icons, not just one pack.

## v2.0.8
- **Texture packs take their place on High, the original way:** the mod's own -uhd folder is only a priority path when it is a complete pack (the original's file-count gate, 2822 files) - a partial or stale download can no longer shadow a texture pack's files and white out sprites. And when a Texture Loader pack is mounted, the mod's folder steps aside entirely so the pack's textures are the ones the game finds first. A mounted pack is detected from its folder in the search paths, not by asking the loader (which crashed the game in v2.0.3). The v2.0.7 fill is kept: sprites a pack's -uhd sheet left out are still rebuilt from the -hd sheet on High.

## v2.0.7
- **True High (UHD) with texture packs - no more falling back to Medium:** every sprite a pack's -uhd sheet left out is now rebuilt from the -hd sheet, with its offset and size doubled so it renders at exactly the right size on High. The pack's own -uhd sprites stay sharp; only the missing ones are filled in from -hd. White buttons, grey icons and purple/black squares should be gone on High with any pack, partial or complete.

## v2.0.6
- **Fixed white buttons / grey icons with partial texture packs:** v2.0.5 only checked that a -uhd sheet's files exist, but a pack can ship a partial -uhd sheet (only the sprites it changed). Texture Loader only stacks sheets of the same quality, and vanilla mobile has no -uhd sheets at all, so the missing sprites could never be filled in - Settings buttons went white and icons went grey. High now counts the sprites in the pack's -uhd sheet and compares them to the vanilla -hd sheet; if the pack's sheet is missing far too many sprites, it falls back to Medium, where the -hd sheet stacks with vanilla and every sprite is present.

## v2.0.5
- **Fixed purple and black missing-texture squares on High:** v2.0.4 only checked the main sheet (GJ_GameSheet) for its .plist and .png, but a pack can ship other sheets' .plist files without their .png images too - and every sprite from a sheet like that renders as purple/black squares. High now checks all the game's -uhd sheets (GJ_GameSheet plus 02-05): the main sheet must be complete, and any other sheet that has a -uhd .plist must also have its -uhd .png. If any sheet is incomplete, it falls back to Medium instead of showing missing textures.

## v2.0.4
- **Fixed the game crashing on startup after v2.0.3:** v2.0.3 asked the loader which mods are loaded while mods were still loading (in the mod's startup code), and the game crashed. That check is removed - the mod's own -uhd folder is added only when it is non-empty again, like v2.0.2, which did not crash. The white-popup fix from v2.0.3 is kept: High still requires BOTH GJ_GameSheet-uhd.plist and its .png, and falls back to Medium if either is missing.

## v2.0.3
- **Texture Pack Mode (new feature):** when you put in a texture pack, the pack now takes the place of the game's textures - and the mod's own downloaded -uhd folder steps aside too, so an old partial download can no longer shadow the pack's files and white-out the UI.
- **Fixed the white Video Options popup on High:** the old check only looked for GJ_GameSheet-uhd.plist, but a pack can ship the .plist without its GJ_GameSheet-uhd.png image. Then every button and popup background from that sheet renders white. High now requires BOTH the .plist and its .png - if either is missing, it falls back to Medium instead of loading a broken sheet, so the game looks right instead of going white.

## v2.0.2
- **Texture Loader compatibility:** High Graphics now works with Texture Loader (geode.texture-loader v1.11.0, the mod you use for packs like KingSammePack). Texture Loader is now an optional dependency, so Geode loads it first when it is installed and its packs are mounted before High Graphics does anything. High Graphics still works without Texture Loader installed. (The first v2.0.2 try also called Texture Loader's API directly from the code to check applied packs - that broke the Android build, so it was removed; the file check through CCFileUtils, which sees Texture Loader packs once they are mounted, is what is used instead.)
- **Kept the v2.0.1 restart fix:** the saved quality is still applied after loadAssets(), not in init(), so a cold start on High no longer caches -hd frames at 4x.

## v2.0.1
- **Fixed High going white / jumbled on restart:** on a cold start with High saved, the saved quality was applied in `LoadingLayer::init()`, before `loadAssets()` and before Texture Loader had mounted its -uhd pack. The game then loaded its sprite sheets with the scale at 4x but no -uhd textures, caching -hd frames at 4x for the whole session - profile page and popups went white / overlapping. The saved quality is now applied after `loadAssets()` runs, so the -uhd pack is mounted first and the caches are purged after the switch, just like switching to High mid-session.

## v2.0.0 - Biggest Update Ever
- **It works now - tested in-game!** High graphics, and all four quality settings, were tested in-game and work. This is the big one: everything below, rolled up into one release.
- **All four graphics settings work - Auto / Low / Medium / High:**
  - **Auto:** was broken - cocos `TextureQuality` has no Auto (only Low=1, Medium=2, High=3), so passing Auto (0) did nothing and it stuck on the previous quality. Auto now resolves to Medium on mobile, like vanilla GD.
  - **Low / Medium:** were broken after High - the `uhd`-first search order was sticky, so they kept loading `-uhd` textures at 1x/2x scale. The search order is now set for every quality: High `uhd, hd, ""`, Medium `hd, ""`, Low `""`.
  - **High:** was jumbled, oversized and white - `updateContentScale` returned early for High, skipping the cache purge, leaving `-hd` frames cached at 2x while the scale was forced to 4.0f. Now it calls the original, sets the search order *before* loading, uses `setContentScaleFactor(4.0f)`, and explicitly purges the texture and sprite-frame caches when the quality changes.
  - **Startup:** the saved setting was ignored on launch (Low/Medium/Auto), and High fell back to Medium every launch because the check only looked at the mod's own config folder and ignored Texture Loader packs. Startup now always applies the saved quality, and the High check goes through `CCFileUtils`, which sees Texture Loader packs - so High sticks.
- **No more white popups:** Settings and Video Options went white/overlapping after switching to High. High now checks that `GJ_GameSheet-uhd.plist` actually exists first, and falls back to Medium instead of loading blank UI sprites if it doesn't.
- **Partial texture packs now work:** the `-uhd` -> `-hd` fallback was deleted in an old commit. Any `-uhd` sprite that doesn't exist now falls back to its `-hd` version, drawn 2x at 4x scale, so icon/UI-only and custom packs (like KingSammePack) don't white-box everything else.
- **Fixed the mod's own texture folder shadowing good files:** it was added as a priority path whenever it merely existed, even empty/partial. Now it is only added when it is non-empty.
- **Crash fixes:** `OptionsLayer` called `getChildByID(...)->setPositionX(...)` with no null checks - now it bails out cleanly if a button is missing. The High Textures popup did `m_links[version][0]` unchecked for 2.2091 (no download link for that version) - now it refuses cleanly and tells you to use a Texture Loader pack instead.
- **Geometry Dash 2.2091 & Geode v6:** built for Geode v6.0.0, Android64, GD 2.2091.
- **Version bump:** `mod.json` and `CMakeLists.txt` both now say 2.0.0.

## v1.2.5
- **Fixed High still going white after switching (video, ~27s):** `CCDirector::updateContentScale` now sets the search order *before* calling the original (v1.2.4 set it after, so the original loaded with the stale order and stale -hd frames survived), and explicitly purges `CCTextureCache` and `CCSpriteFrameCache` when the quality/scale actually changes instead of trusting the original to do it. It also uses `setContentScaleFactor(4.0f)` for High, not just a raw field write.
- **High now checks the pack actually exists:** if `GJ_GameSheet-uhd.plist` is not found (game, Texture Loader pack, or the mod's own folder), High falls back to Medium instead of loading blank/white UI sprites. Settings and Video Options were the white popups in the video.
- **Fixed High not sticking on startup:** `LoadingLayer` gated High on the mod's own config-folder file count (`m_numFiles` / `m_num`, no 2.2091 entry), ignoring Texture Loader packs entirely - so a full -uhd pack applied in Texture Loader (e.g. KingSammePack) was ignored and High fell back to Medium on every launch. That gate is gone; the check now goes through `CCFileUtils`, which sees Texture Loader packs.
- **Restored -uhd -> -hd fallback (generalised):** `CCFileUtils.cpp` was emptied in Nov 28 commits. Any `-uhd` sprite that does not exist now falls back to its `-hd` version, drawn 2x at 4x scale - before, only `game_bg_*` / `groundSquare_*` fell back, so partial packs white-boxed everything else.
- **Fixed `HighGraphics.cpp` priority path:** it added the mod's `-uhd` folder whenever it merely existed, even empty/partial, shadowing good `-hd` files. Now it only adds it when the folder is non-empty.
- **Fixed `OptionsLayer` null derefs:** `customSetup` called `getChildByID(...)->setPositionX(...)` with no null checks. Now it bails out cleanly if the menu or any button is missing.
- **Fixed `HighTexturesPopup` crash for 2.2091:** `m_links` has no 2.2091 entry, and `startDownload` did `m_links[version][0]` unchecked (out of bounds on an empty vector). Now it refuses cleanly and tells the user to use a Texture Loader pack instead.
- **Version bump:** `mod.json` and `CMakeLists.txt` both now say 1.2.5.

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
