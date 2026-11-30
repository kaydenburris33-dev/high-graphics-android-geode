#include <Geode/Geode.hpp>
#include <Geode/modify/LoadingLayer.hpp>
#include "../HighGraphics.hpp"
using namespace geode::prelude;
namespace fs = asp::fs;

class $modify(LoadingLayer) {
    // Apply the saved graphics setting AFTER the game loads its
    // assets, not in init().
    //
    // v2.0.0 bug, restart only: init() ran before loadAssets(),
    // and before Texture Loader had mounted its -uhd pack
    // (e.g. KingSammePack). So on a cold start with High saved,
    // updateContentScale(High) set the scale to 4x and the search
    // order to uhd-first, then loadAssets() loaded the game's
    // sprite sheets WITHOUT the -uhd pack mounted - the -hd
    // frames got cached at 4x scale, and every screen after that
    // (profile page, popups) showed white boxes / overlapping
    // sprites for the whole session. Switching to High mid-session
    // worked, because by then the pack was mounted and the caches
    // were purged after the switch.
    //
    // Fix: let the original loadAssets() run first (base textures
    // load, Texture Loader packs mount), then apply the saved
    // quality. updateContentScale() purges both caches when the
    // quality/scale changes, so the menu / profile load fresh
    // frames at the right scale with the -uhd pack visible.
    // If the saved quality is Medium/Low, nothing changes and
    // nothing is purged.
    void loadAssets() {
        LoadingLayer::loadAssets();

        // GameManager: 0=Auto, 1=Low, 2=Medium, 3=High.
        // Auto has no cocos enum value - resolve it to Medium.
        int saved = GameManager::sharedState()->m_texQuality;
        int resolved = (saved == 0 ? 2 : saved);
        if (resolved < 1 || resolved > 3) resolved = 2;

        CCDirector::get()->updateContentScale(static_cast<TextureQuality>(resolved));
    }
};
