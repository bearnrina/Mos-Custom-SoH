# Build on Windows x64

> These instructions describe the prepared v0.3.0 Beta source. Its matching production snapshot and dependency patches are pending publication.

## Toolchain

The tested build used Visual Studio 2022 with the Desktop development with C++ workload, MSVC v143 (19.44.35229.0), Windows SDK 10.0.26100.0, CMake 4.4.4, Python 3.13, Git and vcpkg at `9a5dfef5d1a0438a7d24856a85bd60f309d355e9`. Use the Visual Studio 17 2022 generator, x64 platform, Release configuration and `x64-windows-static` triplet.

## Prepare inputs

1. Start from the complete release source overlay. Use its libultraship tree, including the local production changes, and its matching Torch tree. See [Dependency revisions](DEPENDENCIES.md).
2. Restore and install the pinned vcpkg ports. For local/offline reuse, point CMake at the installed packages and the exact FetchContent inputs, and place the pinned stb_image.h under the build directory at _deps/stb/stb_image.h and gamecontrollerdb.txt at the build-directory root.
3. Use an isolated build directory. Keep dependency source directories under controlled prefixes that the compiler path mapping can cover. For the tested privacy profile, rebuild the vcpkg-patched static SDL2 2.32.10 and Opus 1.6.1 archives with the static CRT and stable vendor source paths. Supply SDL2, SDL2main and Opus via the release override variables. Keep dependency notices with the output.

Example configure shape using PowerShell variables that you set to your own absolute paths:

```powershell
cmake -S $Source -B $Build -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_TOOLCHAIN_FILE=$VcpkgToolchain" `
  "-DVCPKG_TARGET_TRIPLET=x64-windows-static" `
  "-DVCPKG_INSTALLED_DIR=$VcpkgInstalled" `
  "-DSOH_RELEASE_PATH_MAP=ON" `
  "-DSOH_RELEASE_STAGE_ROOT=$ReleaseOutput" `
  "-DSOH_RELEASE_SDL2_STATIC=$SDL2Static" `
  "-DSOH_RELEASE_SDL2_MAIN=$SDL2Main" `
  "-DSOH_RELEASE_OPUS=$Opus"
cmake --build $Build --config Release --target soh --parallel 2
```

For a cache-backed run add `SOH_REUSE_LOCAL_DEPENDENCIES=ON`, `FETCHCONTENT_FULLY_DISCONNECTED=ON` and the pinned `FETCHCONTENT_SOURCE_DIR_*` overrides once those inputs are available. The qualification build reused local installed ports, fetched source trees and verified remapped archives. A fresh machine build without those inputs remains unverified. `SOH_SKIP_GIT_METADATA` supports a source export without Git metadata.

## Resources and verification

CMake runs the generated-header and resource preparation steps. The extraction descriptions and the required custom asset inputs and tools are included in the source. For an executable-only reproduction, pair the Release executable with the verified matching `soh.o2r`. For asset work, use the repository's `soh-o2r-packer` and corresponding custom resource and shader inputs. Keep stock game data outside the source and release artifacts. Test in a writable isolated directory with player-supplied compatible data. Check x64 PE version, imports, diagnostic strings, path indicators and runtime startup before using a locally rebuilt executable.
