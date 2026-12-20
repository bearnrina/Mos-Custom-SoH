# Building Mo's Custom SoH v0.5.0 Beta — Local Shuffle Edition

This release targets Windows x64 with the static MSVC runtime. It builds the executable and port resources without a ROM. The package includes native extraction definitions. Supply your own supported ROMs or compatible game archives to play. See [installation](INSTALL.md).

## Tools

Use a short writable local path on an NTFS volume and a clean PowerShell 7 session. Install Visual Studio 2022 Community or equivalent with Desktop development with C++, the v143 x64 toolset, Windows SDK, CMake, Git for Windows and 64-bit Python 3. The verified toolchain used MSVC 19.44.35229, MSBuild 17.14.60, SDK 10.0.26100.0, CMake 4.4.4, Python 3.12.16 and PowerShell 7.7. Put cmake, git, tar and python on PATH. Internet access is required for an unseeded setup. Use the complete source snapshot for v0.5.0-beta, including dotfiles. Preserve binary files, zero-length entries and original line endings. No submodule initialization is needed.

## Get the pinned tools and ports

Run these PowerShell commands from the source root. Use new sibling directories for tools, build output and packages. The commands export the pinned port recipes and build scripts without installing a global toolchain. The version lock contains the host and target ports. The archive command deliberately writes to a file to preserve binary data.

~~~powershell
$ErrorActionPreference = 'Stop'
$root = (Get-Location).Path
$base = Split-Path $root -Parent
$v = Join-Path $base 'vcpkg'
$obj = Join-Path $base 'out'
$lock = Get-Content ./build-support/vcpkg-lock.json -Raw | ConvertFrom-Json -AsHashtable
$repo = Join-Path $base 'port-recipes'
git clone --no-checkout --filter=blob:none $lock.repository $repo
if ($LASTEXITCODE) { throw 'Clone failed' }
$ports = $lock.ports.Keys | ForEach-Object { "ports/$_" }
$archive = Join-Path $base 'ports.tar'
git -C $repo archive --format=tar -o $archive $lock.commit scripts triplets .vcpkg-root LICENSE.txt @ports
if ($LASTEXITCODE) { throw 'Port export failed' }
New-Item -ItemType Directory -Path $v | Out-Null
tar -xf $archive -C $v
if ($LASTEXITCODE) { throw 'Port extraction failed' }
$tool = Join-Path $v 'vcpkg.exe'
Invoke-WebRequest 'https://github.com/microsoft/vcpkg-tool/releases/download/2026-09-26/vcpkg.exe' -OutFile $tool
if ((Get-FileHash $tool).Hash -ne '2a4ae1467b9e797964c60c919d057b9e5dc1ec03f4b9632c1150026db25201f2') { throw 'Incorrect vcpkg tool' }
./build-support/Dependencies.ps1 -VcpkgRoot $v
~~~

Use the exact tool and registry pair. The script disables binary package caching, uses a release-only x64-windows-static overlay and remaps dependency source paths. All port libraries, including SDL2, SDL2main and Opus, are compiled in this installation. vcpkg verifies upstream source and tool downloads against its pinned recipes. It can also consume matching upstream source archives and tool downloads placed in its downloads directory. Do not copy installed, packages or buildtrees from another build. The validation run exported the same commit from an existing Git mirror and seeded the verified public tool and raw downloads. A fresh external download of every upstream file was not tested.

## Configure, generate resources and compile

~~~powershell
./build-support/Build.ps1 -VcpkgRoot $v -BuildDir $obj -Python python -Jobs 8
~~~

Pass an absolute path to a Python executable instead if it is outside PATH. The script checks the vendor file hashes, selects the VS 2022 x64 v143 generator, supplies the fresh vcpkg toolchain, generates build.c and properties.h, then builds GenerateSohOtr and soh in Release. The first target compiles the resource packer and processes the port custom directory and graphics shaders. Leave the source tree unchanged. No Git branch, tag, controller database download or manual edits to generated headers are required. An earlier CMake tree may retain other toolchain paths. Use a fresh output directory when changing compilers or dependency roots.

| Output under the build directory | Purpose |
| --- | --- |
| runtime/soh.exe | Windows application |
| soh/soh.o2r | Matching 1,146-entry port archive |
| symbols/soh.pdb | Local debugging only |

## Package

~~~powershell
$dist = Join-Path $base 'release'
python ./build-support/Package.py $obj $dist
if ($LASTEXITCODE) { throw 'Package failed' }
Get-FileHash "$dist/Mos-Custom-SoH-v0.5.0-Beta-Windows-x64.zip"
~~~

The new release directory receives the Windows ZIP and SHA256SUMS.txt. The packager checks the notice manifest and packages the two Release artifacts, player guides, notices and the extraction definitions under soh/assets/yml. Keep build-support/extractor-files.json with the source. It pins the exact paths and SHA-256 values copied into assets. Review upstream definition changes and update the inventory and count together before packaging. No ROM or generated game archive belongs in the source or ZIP. Extract the ZIP into a separate writable directory and follow INSTALL.md. Raw source checkouts, compiler output directories and game archives are unsuitable for a binary release. Compiler and link differences can change hashes. Compare the unpacked resources, metadata and runtime behavior as well.

## Source and dependency provenance

The application derives from Shipwright b51a088b32dec762063a438a88a2a3b7f6d66fdb plus the fork’s gameplay, interface, storage, startup, resource and packaging work. Engine compatibility remains 9.2.3. The [revision manifest](build-support/dependencies.json) identifies upstream revisions and working-file changes. The [port lock](build-support/vcpkg-lock.json) pins vcpkg registry 9a5dfef5d1a0438a7d24856a85bd60f309d355e9. See [component terms](build-support/notices.json), [credits](CREDITS.md) and the full Notices directory.

libultraship and Torch are ordinary source directories. All eleven libultraship changes are included. These affect local dependency handling, Fast3D and GUI state, controller mappings, resource management and safe teardown. Torch uses its integrated static configuration. The separate StormLib source in vendor supplies the Windows MPQ library. Patches for ImGui and StormLib are already reflected in the source. The change lists describe the upstream working copies, including omitted non-Windows docs and backends. The zlib configuration header is generated from its template. The vendored trees are selected build inputs from the listed revisions, without unrelated demos and tests. Do not reset or patch them again. FetchContent is disconnected and mapped to those sources. Optional scripting, standalone extraction, alternate platforms, debug builds, upstream test targets and general CPack installation are outside this build procedure.
