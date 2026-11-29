#include <Geode/Geode.hpp>
#include <Geode/modify/LoadingLayer.hpp>
#include "../HighGraphics.hpp"
using namespace geode::prelude; 
namespace fs = asp::fs;

class $modify(LoadingLayer) {
    // load saved graphics setting instead of medium graphics on startup
    bool init(bool p0) {
        std::string version = Loader::get()->getGameVersion();
        fs::Path path = Mod::get()->getConfigDir();
        HighGraphics* manager = HighGraphics::get();

        // GameManager: 0=Auto, 1=Low, 2=Medium, 3=High.
        // Auto has no cocos enum value - resolve it to Medium on mobile.
        int saved = GameManager::sharedState()->m_texQuality;
        int resolved = (saved == 0 ? 2 : saved);
        if (resolved < 1 || resolved > 3) resolved = 2;

        // 2.2091 has no entry in m_num, so m_num[version] would insert
        // 0 and always pass - even for an empty / partial -uhd folder.
        // Only treat -uhd as complete if we know the count, or if the
        // folder is non-empty for an unknown version.
        auto it = manager->m_num.find(version);
        bool highReady = (path / version).exists() && manager->m_numFiles > 0 &&
            (it == manager->m_num.end() || manager->m_numFiles >= it->second);

        // v1.2.3 bug: this only called updateContentScale when the
        // -uhd folder was complete, so Low / Medium / Auto were ignored
        // on startup when there was no -uhd pack. Now always apply the
        // saved quality - only High needs the -uhd pack. If High was
        // saved but the pack is missing / partial, fall back to Medium
        // instead of loading broken -uhd textures.
        if (resolved == 3 && !highReady) {
            resolved = 2;
        }
        CCDirector::get()->updateContentScale(static_cast<TextureQuality>(resolved));
        
        return LoadingLayer::init(p0);
    }
};
