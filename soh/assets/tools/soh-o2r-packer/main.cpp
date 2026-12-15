// Packs soh/assets/custom into soh.o2r -- the port's own assets, as opposed to anything
// extracted from a rom.
//
// usage: soh-o2r-packer <custom assets dir> <out.o2r> <M.m.p> [shader directory]

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>

#include "Companion.h"
#include "PngTexture.h"

namespace fs = std::filesystem;

// Overlay shaders are read directly from libultraship. Legacy callers may
// still provide a complete assets directory including its own shaders.
static bool StageAssets(const fs::path& root, const fs::path& stage, bool skipShaders) {
    for (auto it = fs::recursive_directory_iterator(root); it != fs::recursive_directory_iterator(); ++it) {
        const auto& entry = *it;
        const auto rel = entry.path().lexically_relative(root);
        if (skipShaders && rel == "shaders" && entry.is_directory()) {
            it.disable_recursion_pending();
            continue;
        }
        if (!entry.is_regular_file()) {
            continue;
        }

        const auto& path = entry.path();
        const auto filename = path.filename().string();
        const auto relative = rel.generic_string();
        if (std::count(filename.begin(), filename.end(), '.') >= 2 && path.extension() == ".png") {
            const auto stem = path.stem().string();
            const auto format = stem.substr(stem.find_last_of('.') + 1);
            if (PngTexture::IsFormat(format)) {
                const auto arc = relative.substr(0, relative.size() - (format.size() + 5));
                if (!PngTexture::Convert(path, stage / arc, format)) return false;
                continue;
            }
        }

        if (relative.find("accessibility") != std::string::npos && path.extension() != ".json") {
            continue;
        }

        const auto destination = stage / rel;
        fs::create_directories(destination.parent_path());
        fs::copy_file(path, destination, fs::copy_options::overwrite_existing);
    }
    return true;
}

int main(int argc, char** argv) {
    if (argc != 4 && argc != 5) {
        fprintf(stderr, "usage: %s <custom assets dir> <out.o2r> <M.m.p> [shader directory]\n", argv[0]);
        return 1;
    }

    const fs::path assetsDir = argv[1];
    const fs::path outPath = argv[2];
    const std::string version = argv[3];

    const fs::path shadersDir = argc == 5 ? fs::path{argv[4]} : fs::path{};

    if (!fs::is_directory(assetsDir)) {
        fprintf(stderr, "not a directory: %s\n", assetsDir.string().c_str());
        return 1;
    }

    if (!shadersDir.empty() && !fs::is_directory(shadersDir)) {
        fprintf(stderr, "not a shader directory: %s\n", shadersDir.string().c_str());
        return 1;
    }

    // Companion::Pack archives a directory as-is, so stage the assets in the shape the archive
    // should have and let torch do the rest.
    const fs::path stage = outPath.string() + ".stage";
    std::error_code ec;
    fs::remove_all(stage, ec);
    fs::create_directories(stage);

    if (!StageAssets(assetsDir, stage, !shadersDir.empty()) ||
        (!shadersDir.empty() && !StageAssets(shadersDir, stage / "shaders", false))) {
        return 1;
    }

    fs::create_directories(outPath.parent_path(), ec);
    fs::remove(outPath, ec);
    Companion::Pack(stage.string(), outPath.string(), ArchiveType::O2R, version);
    fs::remove_all(stage, ec);

    return 0;
}
