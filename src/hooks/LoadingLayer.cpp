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

        // 2.2091 has no entry in m_num, so m_num[version] would insert
        // 0 and always pass - even for an empty / partial -uhd folder.
        // Only apply High when the folder is non-empty, and when we
        // know the expected count, require that many files.
        auto it = manager->m_num.find(version);
        bool complete = (path / version).exists() && manager->m_numFiles > 0 &&
            (it == manager->m_num.end() || manager->m_numFiles >= it->second);
        if (complete) {
            CCDirector::get()->updateContentScale(static_cast<TextureQuality>(GameManager::sharedState()->m_texQuality));
        }
        
        return LoadingLayer::init(p0);
    }
};
