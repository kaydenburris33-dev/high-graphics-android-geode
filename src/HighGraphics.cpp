#include "sha1.hpp"
#include "HighGraphics.hpp"

#include <asp/fs/fs.hpp>
#include <fstream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <cstdint>
#include <cmath>

HighGraphics* HighGraphics::get() {
    static HighGraphics instance;
    return &instance;
}

int HighGraphics::getNumFiles(fs::PathView path) {
    int count = 0;

    if (path.exists()) {
        if (auto it = fs::iterDir(path)) {
            for (const auto& entry : it.unwrap()) {
                if (entry.isErr()) continue;
                if (entry.unwrap().isFile()) count++;
            }
        }

        if ((path / "icons").exists()) {
            if (auto it = fs::iterDir(path / "icons")) {
                for (const auto& entry : it.unwrap()) {
                    if (entry.isErr()) continue;
                    if (entry.unwrap().isFile()) count++;
                }
            }
        }
    }

    return count;
}

std::string HighGraphics::getChecksum(geode::Function<void(int, int, bool)> progressCallback, fs::PathView path) {
    if (!path.exists()) {
        return "";
    }

    if (path.isFile()) {
        return SHA1::from_file(path.string());
    }

    auto it = fs::iterDirRecursive(path);
    if (it.isErr()) {
        return "";
    }

    std::vector<fs::Path> files;
    for (auto const& entry : it.unwrap()) {
        if (entry.isErr()) continue;
        if (entry.unwrap().isFile()) {
            files.push_back(entry.unwrap().path);
        }
    }

    int c = 0;
    int guesstimate = 1.386f * files.size() * std::log2(files.size());

    // if only
    std::sort(files.begin(), files.end(), [&](const fs::Path& a, const fs::Path& b) {
        progressCallback(++c, guesstimate, false);
        auto ra = a.lexicallyRelative(path).value().string();
        auto rb = b.lexicallyRelative(path).value().string();
        return ra < rb;
    });


    int total = static_cast<int>(files.size());
    int processed = 0;

    SHA1 sha;
    for (const auto& fp : files) {
        fs::Path rel = *fp.lexicallyRelative(path);
        std::string relstr = rel.string();

        sha.update(relstr);
        sha.update(std::string(1, '\0'));

        std::ifstream ifs(fp.string(), std::ios::binary);
        if (!ifs) return "";
        sha.update(ifs);

        progressCallback(++processed, total, true);
    }

    return sha.final();
}

$on_mod(Loaded) {
    std::string version = Loader::get()->getGameVersion();
    fs::Path path = Mod::get()->getConfigDir();

    log::info("Game version: {}", version);
    log::info("path: {}", path.string());

    HighGraphics* manager = HighGraphics::get();
    manager->m_numFiles = manager->getNumFiles(path / version);
    // manager->m_checksum = manager->getChecksum(path / version);

    // Texture Pack Mode: when Texture Loader is installed, a
    // texture pack takes the place of the game's textures - the
    // pack's files are used first and the vanilla ones step
    // aside. The mod's own downloaded -uhd folder must step
    // aside too: it is an old, possibly partial set, and if it
    // stays as a priority path it can shadow the pack's files
    // and white-out the UI. So with Texture Loader loaded, do
    // NOT add the mod's own folder at all - the pack is the
    // only -uhd source. Without Texture Loader, keep the old
    // behaviour (non-empty folder only).
    bool textureLoaderLoaded = Loader::get()->isModLoaded("geode.texture-loader");
    if (textureLoaderLoaded) {
        log::info("High Graphics: Texture Loader is loaded, texture pack takes the place of the mod's own -uhd folder");
    } else if ((path / version).exists() && manager->m_numFiles > 0) {
        log::debug("Loading high graphics textures ({} files)", manager->m_numFiles);
        CCFileUtils::get()->addPriorityPath((path / version).string().c_str());
    }
}