#include <Geode/Geode.hpp>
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
        // can ship a sheet's .plist without its .png image. Then
        // cocos loads the plist, finds no texture for it, and
        // every sprite from that sheet renders as purple and
        // black squares - the missing-texture checker - or white
        // boxes. That is what the user saw. So High now checks
        // EVERY sheet the game uses, not just the main one:
        // the main sheet must have BOTH its .plist and its .png,
        // and for every other sheet, if its -uhd .plist exists
        // its -uhd .png must exist too. A sheet with no -uhd
        // .plist at all is fine - it falls back to its -hd sheet.
        // If any sheet is broken, fall back to Medium instead
        // of loading it and showing missing textures.
        if (quality == TextureQuality::kTextureQualityHigh) {
            auto found = [](const char* name) {
                std::string full = CCFileUtils::get()->fullPathForFilename(name, false);
                return !(full.empty() || full == name);
            };
            std::string brokenSheet;
            if (!found("GJ_GameSheet-uhd.plist") || !found("GJ_GameSheet-uhd.png")) {
                brokenSheet = "GJ_GameSheet";
            } else {
                const char* sheets[] = {"GJ_GameSheet02", "GJ_GameSheet03", "GJ_GameSheet04", "GJ_GameSheet05"};
                for (const char* sheet : sheets) {
                    std::string plist = std::string(sheet) + "-uhd.plist";
                    std::string png = std::string(sheet) + "-uhd.png";
                    if (found(plist.c_str()) && !found(png.c_str())) {
                        brokenSheet = sheet;
                        break;
                    }
                }
            }
            if (!brokenSheet.empty()) {
                log::info("High Graphics: {}-uhd sheet is incomplete (plist without its png), falling back to Medium - missing textures would show as purple/black squares", brokenSheet.c_str());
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
