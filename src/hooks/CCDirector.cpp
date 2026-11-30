#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include "../TextureLoader.hpp"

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

        // High needs a real -uhd spritesheet. If the main sheet
        // (GJ_GameSheet-uhd.plist) is not in the game, in a
        // Texture Loader pack (e.g. KingSammePack) or in the mod's
        // own downloaded folder, going High loads blank / white
        // UI sprites - Settings and Video Options go white, as
        // in the video at ~27s. Fall back to Medium instead of
        // loading broken -uhd textures.
        if (quality == TextureQuality::kTextureQualityHigh) {
            // Check for a -uhd sheet in two ways, so High works with
            // Texture Loader (geode.texture-loader, v1.11.0):
            // 1) the Texture Loader API lists the packs actually
            //    applied right now - check each pack's folder for
            //    GJ_GameSheet-uhd.plist directly, instead of trusting
            //    the search-path order (which depends on mod load
            //    order);
            // 2) fall back to CCFileUtils, which sees Texture Loader
            //    packs once they are mounted as texture packs.
            bool hasUhd = false;
            if (geode::texture_loader::isLoaded()) {
                auto packs = geode::texture_loader::getAppliedPacks();
                if (packs) {
                    for (auto const& pack : packs.unwrap()) {
                        if ((pack.resourcesPath / "GJ_GameSheet-uhd.plist").exists()) {
                            hasUhd = true;
                            break;
                        }
                    }
                }
            }
            if (!hasUhd) {
                std::string full = CCFileUtils::get()->fullPathForFilename("GJ_GameSheet-uhd.plist", false);
                hasUhd = !(full.empty() || full == "GJ_GameSheet-uhd.plist");
            }
            if (!hasUhd) {
                log::info("High Graphics: GJ_GameSheet-uhd.plist not found, falling back to Medium (install a full -uhd pack for High)");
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
