#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/CCTextureCache.hpp>
#include <unordered_set>

using namespace geode::prelude;

namespace {
    // Textures that were loaded as an -hd fallback for a missing
    // -uhd request. A sprite built from one of these renders at
    // half size at 4x (the -hd image has half the pixels of the
    // -uhd one the game asked for), so it gets scaled 2x.
    // This is how the ICONS load: GameManager::loadIcon returns
    // a CCTexture2D straight from the texture cache, so the
    // sprite-file hook below never sees them - they need this
    // texture hook instead.
    std::unordered_set<CCTexture2D*> g_hdFallbackTextures;

    // Does the requested file actually exist? fullPathForFilename
    // returns an ABSOLUTE path unchanged, so a plain
    // "full == req" test wrongly reports every absolute path as
    // missing. v2.0.9 did that, so every -uhd texture loaded
    // through an absolute path (every sheet Texture Loader
    // loads, and every icon) was swapped for its -hd version -
    // the pack's -uhd art never showed, and sheet sprites
    // sampled the wrong texture and shrank. Only fall back when
    // the -uhd file is really not there.
    bool uhdFileExists(const std::string& req) {
        if (req.empty()) return false;
        if (req[0] == '/') {
            return CCFileUtils::get()->isFileExist(req);
        }
        auto full = std::string(CCFileUtils::get()->fullPathForFilename(req.c_str(), false));
        return !full.empty() && full != req;
    }
}

// v2.0.9 - icons. When the game asks the texture cache for a
// -uhd file that does not exist (an icon the pack / vanilla
// never shipped in -uhd), load its -hd version instead of
// returning nothing, which is what left icons grey / blank.
class $modify(HGTextureCache, CCTextureCache) {
    CCTexture2D* addImage(const char* path, bool async) {
        if (path) {
            std::string req(path);
            if (req.find("-uhd") != std::string::npos && !uhdFileExists(req)) {
                req.replace(req.find("-uhd"), 4, "-hd");
                auto tex = CCTextureCache::addImage(req.c_str(), async);
                if (tex) g_hdFallbackTextures.insert(tex);
                return tex;
            }
        }
        return CCTextureCache::addImage(path, async);
    }

    void removeAllTextures() {
        g_hdFallbackTextures.clear();
        CCTextureCache::removeAllTextures();
    }
};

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
    // Sprites built directly from a texture (createWithTexture),
    // which is how icons are made. If that texture is an -hd
    // fallback for a missing -uhd request, double the sprite so
    // it renders at the right size on High.
    bool initWithTexture(CCTexture2D* texture) {
        if (!CCSprite::initWithTexture(texture)) return false;
        if (texture && g_hdFallbackTextures.count(texture) && CCDirector::get()->getContentScaleFactor() >= 4.0f) {
            this->setScaleX(this->getScaleX() * 2.0f);
            this->setScaleY(this->getScaleY() * 2.0f);
        }
        return true;
    }

    bool initWithFile(const char* filename) {
        if (filename) {
            std::string req(filename);
            if (req.find("-uhd") != std::string::npos) {
                if (!uhdFileExists(req)) {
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
