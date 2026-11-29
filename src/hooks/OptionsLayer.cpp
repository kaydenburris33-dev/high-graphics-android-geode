#include <Geode/Geode.hpp>
#include <Geode/modify/OptionsLayer.hpp>
using namespace geode::prelude;

class $modify(AltOptionsLayer, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();

        // Null guards (code rot): the old code called
        // getChildByID(...)->setPositionX(...) with no checks.
        // If any of these buttons is missing (different GD
        // version, another mod, a different layout) that is a
        // null deref crash. Bail out cleanly instead.
        auto menu = this->m_mainLayer ? this->m_mainLayer->getChildByID("options-menu") : nullptr;
        if (!menu) return;
        auto optionsBtn = menu->getChildByID("options-button");
        auto accountBtn = menu->getChildByID("account-button");
        auto howToBtn = menu->getChildByID("how-to-play-button");
        if (!optionsBtn || !accountBtn || !howToBtn) return;

        optionsBtn->setPositionX(accountBtn->getPositionX());
        if (!menu->getChildByID("graphics-button")) {
            auto videoButton = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Graphics", 130, 0, 1.0, true, "goldFont.fnt", "GJ_button_01.png", 0.0),
                this,
                menu_selector(AltOptionsLayer::onAltVideo)
            );
            videoButton->setContentSize(optionsBtn->getContentSize());
            videoButton->setPosition({howToBtn->getPositionX(), optionsBtn->getPositionY()});
            videoButton->setID("graphics-button");
            menu->addChild(videoButton);
        }
    }

    void onAltVideo(CCObject* sender) {
        VideoOptionsLayer::create()->show();
    }
};
