#include <Geode/Geode.hpp>
#include <Geode/modify/LoadingLayer.hpp>
#include "../HighGraphics.hpp"
using namespace geode::prelude;
namespace fs = asp::fs;

class $modify(LoadingLayer) {
    // Load saved graphics setting instead of Medium on startup.
    // v1.2.4 bug: this gated High on the mod's own config-folder
    // file count (m_numFiles / m_num), which has no 2.2091 entry
    // and ignores Texture Loader packs entirely - so a full -uhd
    // pack applied in Texture Loader (e.g. KingSammePack) was
    // ignored and High silently fell back to Medium on every
    // launch. That gate is gone: CCDirector::updateContentScale
    // now checks (via CCFileUtils, which sees Texture Loader
    // packs) whether GJ_GameSheet-uhd.plist actually exists,
    // and only falls back to Medium when it really is missing.
    bool init(bool p0) {
        // GameManager: 0=Auto, 1=Low, 2=Medium, 3=High.
        // Auto has no cocos enum value - resolve it to Medium.
        int saved = GameManager::sharedState()->m_texQuality;
        int resolved = (saved == 0 ? 2 : saved);
        if (resolved < 1 || resolved > 3) resolved = 2;

        CCDirector::get()->updateContentScale(static_cast<TextureQuality>(resolved));

        return LoadingLayer::init(p0);
    }
};
