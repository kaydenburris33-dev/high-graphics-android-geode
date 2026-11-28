#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>

using namespace geode::prelude;

class $modify(HGDirector, CCDirector) {
    void updateContentScale(TextureQuality quality) {
        if (quality == TextureQuality::kTextureQualityHigh) {
            this->m_eTextureQuality = TextureQuality::kTextureQualityHigh;
            this->setContentScaleFactor(4.0f);
            CCFileUtils::get()->setSearchResolutionsOrder({"uhd", "hd", ""});
            return;
        }
        CCDirector::updateContentScale(quality);
    }
};
