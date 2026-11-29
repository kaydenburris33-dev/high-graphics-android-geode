#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>

using namespace geode::prelude;

class $modify(HGDirector, CCDirector) {
    void updateContentScale(TextureQuality quality) {
        // Set the search order BEFORE the original runs, so it looks
        // for -uhd first, then -hd, then the default textures.
        if (quality == TextureQuality::kTextureQualityHigh) {
            CCFileUtils::get()->setSearchResolutionsOrder({"uhd", "hd", ""});
        }
        // Call the original FIRST. This is the fix: the previous
        // version returned early here for High, skipping the original
        // updateContentScale entirely. That left the old -hd sprite
        // frames cached while the scale was forced to 4.0f, so UI
        // buttons, popups and backgrounds rendered jumbled, oversized
        // and white - exactly the screenshots.
        // The original Weebify mod did it this way: original first,
        // then force the 4x scale.
        CCDirector::updateContentScale(quality);
        if (quality == TextureQuality::kTextureQualityHigh) {
            this->m_eTextureQuality = TextureQuality::kTextureQualityHigh;
            this->m_fContentScaleFactor = 4.f;
        }
    }
};
