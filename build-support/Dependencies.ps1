param([Parameter(Mandatory)][string]$VcpkgRoot)
$ErrorActionPreference='Stop'
$env:VCPKG_ROOT=(Resolve-Path $VcpkgRoot).Path
$env:VCPKG_BINARY_SOURCES='clear'
$env:VCPKG_DISABLE_METRICS='1'
$env:VCPKG_DOWNLOADS=Join-Path $env:VCPKG_ROOT downloads
$ports='zlib bzip2 libzip libpng sdl2 sdl2-net glew glfw3 nlohmann-json tinyxml2 spdlog libogg libvorbis opus opusfile'.Split(' ')
& "$env:VCPKG_ROOT/vcpkg.exe" install @ports --triplet=x64-windows-static "--overlay-triplets=$PSScriptRoot" --no-binarycaching
if($LASTEXITCODE){throw 'Dependency build failed'}
