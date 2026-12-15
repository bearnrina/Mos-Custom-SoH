#include "GregforceFanfare.h"
#include "ship/Context.h"
#include "ship/resource/File.h"
#include "ship/resource/ResourceManager.h"
#include "ship/resource/archive/ArchiveManager.h"
#include <cstring>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#endif

namespace {
// Only descriptors and channels of the verified stereo revision are supported.
// No music is embedded. Check raw mounted bytes before any XML importer runs.
struct RequiredFile { const char* path; size_t bytes; const char* sha256; };
constexpr RequiredFile required[] = {
    {"custom/samples/Zelda MM - Dungeon Appears.wav_L_SAMPLE.xml", 208, "73389ef79ea0a26028c4435142fec234ec8da3ba8e0c45f281e8808e70ee1530"},
    {"custom/sampleData/Zelda MM - Dungeon Appears.wav_L", 28510, "f23489ac96ef350fa05cd38d6b9d91f1d78a450df18cac2eacebf584e09dac4b"},
    {"custom/samples/Zelda MM - Dungeon Appears.wav_R_SAMPLE.xml", 208, "dfa881a110d9f69c7b4f764e36c2be925a0f232c514c20e565d50c19636f374d"},
    {"custom/sampleData/Zelda MM - Dungeon Appears.wav_R", 28508, "7568712f1affad3152d6be768e91282c33c93ae03e4a772cd20f4a3969b4cf21"},
    {GREGFORCE_FANFARE_FONT, 1141, "811b00b3ebdb4f79829b6ca02698ca648ddc9467f454185e953bafb5fec869ff"},
    {GREGFORCE_FANFARE_RESOURCE, 449, "eeb748d4a9ef1a43ba67c919da11ca9dd11cec6d91f46d3387f7dfafc1f7b1d7"},
};
}

extern "C" int GregforceFanfare_Compatible() {
#ifdef _WIN32
    try {
        auto archives = Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager();
        if (!archives->HasFile(GREGFORCE_FANFARE_RESOURCE)) return 0;
        for (const auto& entry : required) {
            std::string path(entry.path);
            if (!archives->HasFile(path) || archives->HasFile("alt/" + path) ||
                archives->HasFile(path + ".meta")) return 0;
            auto file = archives->LoadFile(path);
            if (!file || !file->Buffer || file->Buffer->size() != entry.bytes) return 0;
            unsigned char digest[32];
            if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                           reinterpret_cast<PUCHAR>(file->Buffer->data()), static_cast<ULONG>(entry.bytes),
                           digest, sizeof(digest)) != 0) return 0;
            constexpr char hex[] = "0123456789abcdef";
            for (size_t i = 0; i < sizeof(digest); ++i) {
                if (hex[digest[i] >> 4] != entry.sha256[2*i] ||
                    hex[digest[i] & 15] != entry.sha256[2*i+1]) return 0;
            }
        }
        return 1;
    } catch (...) {
        return 0;
    }
#else
    return 0;
#endif
}
