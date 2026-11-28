#include <Geode/Geode.hpp>
#include <Geode/modify/CCFileUtils.hpp>

using namespace geode::prelude;

class $modify(HGFileUtils, CCFileUtils) {
    gd::string fullPathForFilename(const char* filename, bool resolveDirectory) {
        auto path = CCFileUtils::fullPathForFilename(filename, resolveDirectory);
        std::string str = path;

        // If a -uhd file wasn't found in any active Texture Loader pack, fall back to -hd
        if (str.empty() || !this->isFileExist(str)) {
            std::string req(filename);
            auto pos = req.find("-uhd");
            if (pos != std::string::npos) {
                req.replace(pos, 4, "-hd");
                return CCFileUtils::fullPathForFilename(req.c_str(), resolveDirectory);
            }
        }
        return path;
    }
};
