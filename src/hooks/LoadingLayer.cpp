#include <Geode/Geode.hpp>
#include <Geode/modify/LoadingLayer.hpp>
#include <Geode/modify/CCSpriteFrameCache.hpp>
#include <cmath>
#include <cstdlib>
#include "../HighGraphics.hpp"
using namespace geode::prelude;
namespace fs = asp::fs;

namespace {
    std::string joinPathStr(const std::string& dir, const std::string& file) {
        if (dir.empty()) return file;
        if (dir.back() == '/') return dir + file;
        return dir + "/" + file;
    }

    // First search path that has the file (the pack's copy wins),
    // or empty if it is nowhere.
    std::string findFirstFile(const std::string& name) {
        for (auto const& dir : CCFileUtils::get()->getSearchPaths()) {
            std::string p = joinPathStr(dir, name);
            if (CCFileUtils::get()->isFileExist(p)) return p;
        }
        return {};
    }

    // v2.0.7 - true High with texture packs.
    //
    // The problem: a pack's -uhd sheet is often PARTIAL - it only
    // has the sprites the pack changed. Texture Loader only stacks
    // sheets of the SAME quality, and vanilla mobile has NO -uhd
    // sheets at all, so the sprites the pack left out could never
    // be filled in: once the pack's -uhd plist was found, the -hd
    // fallback never ran, and those sprites rendered white (the
    // Settings buttons) or as purple/black squares. v2.0.5/2.0.6
    // dodged that by falling back to Medium for partial packs -
    // but the user wants real High, not Medium.
    //
    // The fix: rebuild every missing -uhd sprite from the -hd
    // sheet. A cocos sprite frame is just a rect into a texture
    // plus an offset and an original size, all in texture pixels,
    // and the sprite's on-screen size is originalSize / content
    // scale factor (4x on High). So a frame built from the -hd
    // texture, with the -hd rect but offset and original size
    // DOUBLED, renders at exactly the right size on High - the
    // GPU stretches the -hd pixels 2x, which is the best possible
    // picture without a real -uhd source. The pack's own -uhd
    // sprites are already in the cache and are left alone, so
    // they stay sharp; only the missing ones are filled in.
    // The -hd texture is only loaded for a sheet that actually
    // has missing sprites, so a complete pack costs nothing.
    void fillMissingUHDFrames() {
        auto cache = CCSpriteFrameCache::get();
        const char* sheets[] = {"GJ_GameSheet", "GJ_GameSheet02", "GJ_GameSheet03", "GJ_GameSheet04", "GJ_GameSheet05"};
        for (const char* sheet : sheets) {
            std::string hdPlistPath = findFirstFile(std::string(sheet) + "-hd.plist");
            if (hdPlistPath.empty()) continue;
            auto dict = CCDictionary::createWithContentsOfFileThreadSafe(hdPlistPath.c_str());
            if (!dict) continue;
            auto frames = static_cast<CCDictionary*>(dict->objectForKey("frames"));
            auto metadata = static_cast<CCDictionary*>(dict->objectForKey("metadata"));
            if (!frames) { dict->release(); continue; }
            int format = 0;
            if (metadata) {
                auto f = metadata->valueForKey("format");
                if (f) format = f->intValue();
            }
            struct Missing { std::string name; CCDictionary* dict; };
            std::vector<Missing> missing;
            // Use the same iteration and cache access Texture
            // Loader's own PlistRewrite uses - those calls are
            // proven to compile in this codebase.
            for (auto const& [frameName, frameDict] : CCDictionaryExt<std::string, CCDictionary*>(frames)) {
                if (cache->m_pSpriteFrames->objectForKey(frameName)) continue;
                missing.push_back({frameName, frameDict});
            }
            if (missing.empty()) { dict->release(); continue; }
            std::string texName;
            if (metadata) {
                auto tf = metadata->valueForKey("textureFileName");
                if (tf) texName = tf->getCString();
            }
            if (texName.empty()) texName = std::string(sheet) + "-hd.png";
            std::string texPath = findFirstFile(texName);
            if (texPath.empty()) { dict->release(); continue; }
            auto texture = CCTextureCache::sharedTextureCache()->addImage(texPath.c_str(), false);
            if (!texture) { dict->release(); continue; }
            int filled = 0;
            for (auto const& m : missing) {
                auto fd = m.dict;
                auto frame = new CCSpriteFrame();
                bool ok = false;
                if (format == 0) {
                    float x = fd->valueForKey("x")->floatValue();
                    float y = fd->valueForKey("y")->floatValue();
                    float w = fd->valueForKey("width")->floatValue();
                    float h = fd->valueForKey("height")->floatValue();
                    float ox = fd->valueForKey("offsetX")->floatValue();
                    float oy = fd->valueForKey("offsetY")->floatValue();
                    float ow = std::abs(fd->valueForKey("originalWidth")->intValue());
                    float oh = std::abs(fd->valueForKey("originalHeight")->intValue());
                    ok = frame->initWithTexture(texture, CCRectMake(x, y, w, h), false, CCPointMake(ox * 2, oy * 2), CCSizeMake(ow * 2, oh * 2));
                } else if (format == 1 || format == 2) {
                    CCRect rect = CCRectFromString(fd->valueForKey("frame")->getCString());
                    bool rotated = (format == 2) && fd->valueForKey("rotated")->boolValue();
                    CCPoint offset = CCPointFromString(fd->valueForKey("offset")->getCString());
                    CCSize sourceSize = CCSizeFromString(fd->valueForKey("sourceSize")->getCString());
                    ok = frame->initWithTexture(texture, rect, rotated, CCPointMake(offset.x * 2, offset.y * 2), CCSizeMake(sourceSize.width * 2, sourceSize.height * 2));
                } else if (format == 3) {
                    CCSize spriteSize = CCSizeFromString(fd->valueForKey("spriteSize")->getCString());
                    CCPoint spriteOffset = CCPointFromString(fd->valueForKey("spriteOffset")->getCString());
                    CCSize spriteSourceSize = CCSizeFromString(fd->valueForKey("spriteSourceSize")->getCString());
                    CCRect textureRect = CCRectFromString(fd->valueForKey("textureRect")->getCString());
                    bool rotated = fd->valueForKey("textureRotated")->boolValue();
                    // The rect is the textureRect itself, in the
                    // texture's pixels - rebuilding it from spriteSize
                    // swaps width/height for rotated sprites. (This is
                    // what Texture Loader's PlistRewrite does.)
                    ok = frame->initWithTexture(texture, textureRect, rotated, CCPointMake(spriteOffset.x * 2, spriteOffset.y * 2), CCSizeMake(spriteSourceSize.width * 2, spriteSourceSize.height * 2));
                    if (auto aliases = static_cast<CCArray*>(fd->objectForKey("aliases"))) {
                        auto key = new CCString(m.name);
                        for (unsigned i = 0; i < aliases->count(); ++i) {
                            auto alias = static_cast<CCString*>(aliases->objectAtIndex(i));
                            cache->m_pSpriteFramesAliases->setObject(key, alias->getCString());
                        }
                        key->release();
                    }
                }
                if (ok) {
                    cache->m_pSpriteFrames->setObject(frame, m.name);
                    ++filled;
                }
                frame->release();
            }
            if (filled > 0) {
                log::info("High Graphics: filled {} missing -uhd sprites in {} from its -hd sheet (true High with a partial pack)", filled, sheet);
            }
            dict->release();
        }
    }
}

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

        if (resolved == 3) {
            // If updateContentScale just changed the quality, it
            // purged the caches - the sheets need reloading before
            // the fill can see what is missing. Re-add them here
            // (a no-op if they are already loaded, thanks to the
            // cache's loaded-file list), then fill the gaps.
            auto cache = CCSpriteFrameCache::get();
            const char* sheets[] = {"GJ_GameSheet", "GJ_GameSheet02", "GJ_GameSheet03", "GJ_GameSheet04", "GJ_GameSheet05"};
            for (const char* sheet : sheets) {
                std::string plist = std::string(sheet) + ".plist";
                cache->addSpriteFramesWithFile(plist.c_str());
            }
            fillMissingUHDFrames();
        }
    }
};
