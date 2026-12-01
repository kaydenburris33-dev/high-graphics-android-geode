#include <Geode/Geode.hpp>
#include <fstream>
#include <iterator>
#include <Geode/modify/CCDirector.hpp>

using namespace geode::prelude;

class $modify(HGDirector, CCDirector) {
    void updateContentScale(TextureQuality quality) {
        // GameManager saves 0=Auto, 1=Low, 2=Medium, 3=High.
        // cocos TextureQuality is only 1=Low, 2=Medium, 3=High -
        // there is NO Auto in the enum. VideoOptionsLayer passes
        // Auto (0) straight to this function on Apply, and
        // LoadingLayer passes it on startup. If we passed 0 to the
        // original, it would do nothing and keep whatever quality
        // was set before - so Auto would stick on High after
        // switching away from it. Resolve Auto to Medium on mobile.
        int q = static_cast<int>(quality);
        if (q == 0) {
            int saved = GameManager::sharedState()->m_texQuality;
            q = (saved == 0 ? 2 : saved);
            if (q < 1 || q > 3) q = 2;
            quality = static_cast<TextureQuality>(q);
        }

        auto oldQuality = this->m_eTextureQuality;
        float oldScale = this->getContentScaleFactor();

        // Set the search order BEFORE calling the original, so the
        // original loads textures with the right order in the first
        // place. v1.2.4 set it after the original, so the original
        // loaded with the stale order and the cached -hd frames
        // stayed - that is why popups went white after switching
        // to High in the video.
        // Search order is sticky - once High sets it to uhd-first,
        // Low/Medium would keep loading -uhd textures at 1x/2x
        // scale if we don't reset it here for every quality.
        auto setOrder = [](TextureQuality qq) {
            if (qq == TextureQuality::kTextureQualityHigh) {
                CCFileUtils::get()->setSearchResolutionsOrder({"uhd", "hd", ""});
            } else if (qq == TextureQuality::kTextureQualityMedium) {
                CCFileUtils::get()->setSearchResolutionsOrder({"hd", ""});
            } else {
                CCFileUtils::get()->setSearchResolutionsOrder({""});
            }
        };
        setOrder(quality);

        // High needs real, COMPLETE -uhd spritesheets. A pack
        // can ship a sheet's .plist without its .png image, or
        // with only the sprites it changed - a PARTIAL plist.
        // Then every sprite the pack left out renders white
        // (the Settings buttons in the user's video) or as
        // purple and black squares (the missing-texture checker).
        // Texture Loader only stacks sheets of the SAME quality
        // across packs, and vanilla mobile has NO -uhd sheets at
        // all - so a partial -uhd sheet can never be filled in:
        // once its -uhd plist is found, the -hd fallback never
        // runs, and the missing sprites stay missing. So High
        // now checks every sheet's completeness: the -uhd plist
        // found first (the pack's) must have nearly as many
        // sprites as the -hd plist found last (vanilla's). If
        // it has far fewer, the sheet is partial and the game
        // falls back to Medium, where the -hd sheet stacks with
        // vanilla and every sprite is present. A sheet with no
        // -uhd plist at all is fine - it falls back to -hd.
        if (quality == TextureQuality::kTextureQualityHigh) {
            auto join = [](const std::string& dir, const std::string& file) {
                if (dir.empty()) return file;
                if (dir.back() == '/') return dir + file;
                return dir + "/" + file;
            };
            auto findFirst = [&](const std::string& name) {
                for (auto const& dir : CCFileUtils::get()->getSearchPaths()) {
                    std::string p = join(dir, name);
                    if (CCFileUtils::get()->isFileExist(p)) return p;
                }
                return std::string{};
            };
            auto findLast = [&](const std::string& name) {
                auto paths = CCFileUtils::get()->getSearchPaths();
                for (auto it = paths.rbegin(); it != paths.rend(); ++it) {
                    std::string p = join(*it, name);
                    if (CCFileUtils::get()->isFileExist(p)) return p;
                }
                return std::string{};
            };
            auto frameCount = [](const std::string& path) {
                std::ifstream in(path, std::ios::binary);
                if (!in) return 0;
                std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                int count = 0; size_t pos = 0;
                const std::string needle = ".png</key>";
                while ((pos = data.find(needle, pos)) != std::string::npos) { ++count; pos += needle.size(); }
                return count;
            };
            auto sheetOk = [&](const char* sheet, bool required) {
                std::string uhdPath = findFirst(std::string(sheet) + "-uhd.plist");
                if (uhdPath.empty()) return !required;
                if (findFirst(std::string(sheet) + "-uhd.png").empty()) return false;
                std::string hdPath = findLast(std::string(sheet) + "-hd.plist");
                int uhdFrames = frameCount(uhdPath);
                int hdFrames = frameCount(hdPath);
                if (hdFrames > 0 && uhdFrames > 0 && uhdFrames * 10 < hdFrames * 9) return false;
                return true;
            };
            std::string brokenSheet;
            if (!sheetOk("GJ_GameSheet", true)) brokenSheet = "GJ_GameSheet";
            else {
                const char* sheets[] = {"GJ_GameSheet02", "GJ_GameSheet03", "GJ_GameSheet04", "GJ_GameSheet05"};
                for (const char* sheet : sheets) {
                    if (!sheetOk(sheet, false)) { brokenSheet = sheet; break; }
                }
            }
            if (!brokenSheet.empty()) {
                log::info("High Graphics: {}-uhd sheet is partial (far fewer sprites than the vanilla -hd sheet), falling back to Medium - the pack's missing sprites would render white or as purple/black squares", brokenSheet.c_str());
                q = 2;
                quality = static_cast<TextureQuality>(q);
                setOrder(quality);
            }
        }

        // Call the original - it is supposed to purge the old
        // texture cache and reload sprite frames.
        CCDirector::updateContentScale(quality);

        if (quality == TextureQuality::kTextureQualityHigh) {
            // setContentScaleFactor (not just a raw field write)
            // so any side-effects in the setter run, then make
            // sure both fields agree - a 4x scale with a Medium
            // quality flag is what caused .plist / texture
            // mismatches (half-size frames, white boxes).
            this->setContentScaleFactor(4.0f);
            this->m_eTextureQuality = TextureQuality::kTextureQualityHigh;
            this->m_fContentScaleFactor = 4.f;
        } else if (quality == TextureQuality::kTextureQualityMedium) {
            this->m_eTextureQuality = TextureQuality::kTextureQualityMedium;
        } else {
            this->m_eTextureQuality = TextureQuality::kTextureQualityLow;
        }

        // Do NOT trust the original to have purged the caches:
        // v1.2.3/1.2.4 relied on that and the video shows the
        // stale -hd frames survived a High switch. If the quality
        // or scale actually changed, purge both caches explicitly
        // so the next scene / popup loads fresh frames at the
        // new scale. Callers (VideoOptions onApply -> reloadAll,
        // LoadingLayer -> init) reload right after this.
        if (oldQuality != quality || oldScale != this->getContentScaleFactor()) {
            CCTextureCache::sharedTextureCache()->removeAllTextures();
            CCSpriteFrameCache::sharedSpriteFrameCache()->removeSpriteFrames();
        }
    }
};
