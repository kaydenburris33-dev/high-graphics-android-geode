#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/CCTextureCache.hpp>

using namespace geode::prelude;

static std::string resolveUhdFallback(const char* filename) {
    if (!filename) return "";
    std::string req(filename);
    // ONLY fall back for standalone background and ground textures (never spritesheets!)
    if (req.find("game_bg_") == std::string::npos && req.find("groundSquare_") == std::string::npos) {
        return "";
    }
    auto pos = req.find("-uhd");
    if (pos != std::string::npos) {
        auto full = std::string(CCFileUtils::get()->fullPathForFilename(req.c_str(), false));
        if (full.empty() || full == req) {
            req.replace(pos, 4, "-hd");
            return req;
        }
    }
    return "";
}

class $modify(HGTextureCache, CCTextureCache) {
    CCTexture2D* addImage(const char* path, bool idk) {
        auto fallback = resolveUhdFallback(path);
        if (!fallback.empty()) {
            return CCTextureCache::addImage(fallback.c_str(), idk);
        }
        return CCTextureCache::addImage(path, idk);
    }
};

class $modify(HGSprite, CCSprite) {
    bool initWithFile(const char* filename) {
        auto fallback = resolveUhdFallback(filename);
        if (!fallback.empty()) {
            if (!CCSprite::initWithFile(fallback.c_str())) return false;
            if (CCDirector::get()->getContentScaleFactor() >= 4.0f) {
                this->setScaleX(this->getScaleX() * 2.0f);
                this->setScaleY(this->getScaleY() * 2.0f);
            }
            return true;
        }
        return CCSprite::initWithFile(filename);
    }
};
