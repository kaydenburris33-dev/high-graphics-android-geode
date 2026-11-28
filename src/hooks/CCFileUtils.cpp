#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>

using namespace geode::prelude;

class $modify(HGSprite, CCSprite) {
    bool initWithFile(const char* filename) {
        if (filename) {
            std::string req(filename);
            if ((req.find("game_bg_") != std::string::npos || req.find("groundSquare_") != std::string::npos) && req.find("-uhd") != std::string::npos) {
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
