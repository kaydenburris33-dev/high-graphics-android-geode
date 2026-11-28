#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>

using namespace geode::prelude;

class $modify(HGDirector, CCDirector) {
    void updateContentScale(TextureQuality quality) {
        CCDirector::updateContentScale(quality);
        if (quality == TextureQuality::kTextureQualityHigh) {
            this->setContentScaleFactor(4.0f);
        } else if (quality == TextureQuality::kTextureQualityMedium) {
            this->setContentScaleFactor(2.0f);
        } else if (quality == TextureQuality::kTextureQualityLow) {
            this->setContentScaleFactor(1.0f);
        }
    }
};
