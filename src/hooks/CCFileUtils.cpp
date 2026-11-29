#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>

using namespace geode::prelude;

// Restored (generalised) -uhd -> -hd fallback.
// This was removed in Nov 28 commits, leaving CCFileUtils.cpp
// empty. Before that it only fell back for game_bg_* and
// groundSquare_* - so any other sprite in a partial -uhd pack
// (icon / UI-only packs, custom packs like KingSammePack) would
// load a missing -uhd file and render as a white box.
// Now: any sprite explicitly requested as -uhd that does not
// exist falls back to its -hd version, drawn 2x larger at a
// 4x content scale so it stays the same size on screen.
class $modify(HGSprite, CCSprite) {
    bool initWithFile(const char* filename) {
        if (filename) {
            std::string req(filename);
            if (req.find("-uhd") != std::string::npos) {
                auto full = std::string(CCFileUtils::get()->fullPathForFilename(req.c_str(), false));
                if (full.empty() || full == req) {
                    req.replace(req.find("-uhd"), 4, "-hd");
                    if (!CCSprite::initWithFile(req.c_str())) return false;
                    if (CCDirector::get()->getContentScaleFactor() >= 4.0f) {
                        this->setScaleX(this->getScaleX() * 2.0f);
                        this->setScaleY(this->getScaleY() * 2.0f);
                    }
                    return true;
                }
            }
        }
        return CCSprite::initWithFile(filename);
    }
};
