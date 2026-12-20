param([Parameter(Mandatory)][string]$VcpkgRoot,[Parameter(Mandatory)][string]$BuildDir,
      [string]$Python='python',[int]$Jobs=8)
$ErrorActionPreference='Stop'
$src=(Resolve-Path "$PSScriptRoot/..").Path
$env:VCPKG_ROOT=(Resolve-Path $VcpkgRoot).Path
$env:VCPKG_DISABLE_METRICS='1'
$toolchain="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
$pythonExe=(Get-Command $Python -CommandType Application | Select-Object -First 1).Source
$cmake=(Get-Command cmake -CommandType Application | Select-Object -First 1).Source
$hashes=Get-Content "$PSScriptRoot/vendor-sha256.json" -Raw | ConvertFrom-Json -AsHashtable
foreach($f in $hashes.Keys){
 if((Get-FileHash -LiteralPath "$src/$f").Hash -ne $hashes[$f]){throw "Vendor checksum mismatch for $f"}
}
& $cmake -S $src -B $BuildDir -G "Visual Studio 17 2022" -A x64 -T v143 "-DCMAKE_TOOLCHAIN_FILE=$toolchain" "-DPython3_EXECUTABLE=$pythonExe" -DVCPKG_TARGET_TRIPLET=x64-windows-static -DMO_BUILD_POLICY=Public -DVCPKG_MANIFEST_MODE=OFF '-DCMAKE_CONFIGURATION_TYPES=Debug;Release' -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF -DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF
if($LASTEXITCODE){throw 'Configure failed'}
foreach ($target in 'GenerateSohOtr','soh'){
 & $cmake --build $BuildDir --config Release --target $target --parallel $Jobs
 if($LASTEXITCODE){throw "Build of $target failed"}
}
Get-FileHash "$BuildDir/runtime/soh.exe","$BuildDir/soh/soh.o2r" | Format-List
