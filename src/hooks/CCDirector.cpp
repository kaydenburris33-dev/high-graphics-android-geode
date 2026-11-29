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
        // switching away from it. Resolve Auto to Medium on mobile,
        // like vanilla GD / qimiko's GDPS code does.
        int q = static_cast<int>(quality);
        if (q == 0) {
            int saved = GameManager::sharedState()->m_texQuality;
            q = (saved == 0 ? 2 : saved);
            if (q < 1 || q > 3) q = 2;
            quality = static_cast<TextureQuality>(q);
        }

        // Call the original FIRST, so it purges the old texture
        // cache and reloads sprite frames (v1.2.3 fix).
        CCDirector::updateContentScale(quality);

        // Then set the search order for EVERY quality, not just High.
        // setSearchResolutionsOrder is sticky - once High sets it to
        // uhd-first, Low/Medium would keep loading -uhd textures at
        // 1x/2x scale and jumble again if we don't reset it here.
        // Setting it after the original means our order wins even
        // if the original sets one itself.
        if (quality == TextureQuality::kTextureQualityHigh) {
            CCFileUtils::get()->setSearchResolutionsOrder({"uhd", "hd", ""});
            this->m_eTextureQuality = TextureQuality::kTextureQualityHigh;
            this->m_fContentScaleFactor = 4.f;
        } else if (quality == TextureQuality::kTextureQualityMedium) {
            CCFileUtils::get()->setSearchResolutionsOrder({"hd", ""});
        } else { // Low
            CCFileUtils::get()->setSearchResolutionsOrder({""});
        }
    }
};
