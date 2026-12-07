param([string]$ToolRoot='')
$ErrorActionPreference='Stop'
if ($ToolRoot) {
$taskVC=Join-Path $ToolRoot 'msvc/VC/Tools/MSVC/14.44.35207'
$taskSDK=Join-Path $ToolRoot 'sdk-extracted/Windows Kits/10'
$taskCMake=Join-Path $ToolRoot 'tools/cmake-3.31.8-windows-x86_64/bin'
$taskNinja=Join-Path $ToolRoot 'tools/ninja'
$env:PATH="$taskVC/bin/Hostx64/x64;$taskSDK/bin/10.0.26100.0/x64;$taskCMake;$taskNinja;$env:PATH"
$env:INCLUDE="$taskVC/include;$taskSDK/Include/10.0.26100.0/ucrt;$taskSDK/Include/10.0.26100.0/shared;$taskSDK/Include/10.0.26100.0/um;$taskSDK/Include/10.0.26100.0/winrt"
$env:LIB="$taskVC/lib/x64;$taskSDK/Lib/10.0.26100.0/ucrt/x64;$taskSDK/Lib/10.0.26100.0/um/x64"
}
if (!$ToolRoot) { $taskCMake=Split-Path (Get-Command cmake).Source -Parent }
& "$taskCMake/cmake.exe" -S $PSScriptRoot -B "$PSScriptRoot/build-universal" -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE) { throw 'Configuration failed' }
& "$taskCMake/cmake.exe" --build "$PSScriptRoot/build-universal" --parallel 4
if ($LASTEXITCODE) { throw 'Build failed' }
& "$taskCMake/ctest.exe" --test-dir "$PSScriptRoot/build-universal" --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed' }
& "$taskCMake/cmake.exe" --install "$PSScriptRoot/build-universal" --prefix "$PSScriptRoot/package" --component Mod
if ($LASTEXITCODE) { throw 'Staging failed' }
