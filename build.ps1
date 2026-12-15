[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string] $Configuration = 'Debug',

    [ValidateSet('CocosEnvironmentTest', 'KitchenRush')]
    [string] $Target = 'CocosEnvironmentTest',

    [string] $EngineRoot = (Join-Path $PSScriptRoot '..\Engines\cocos2d-x-3.17.2'),
    [string] $BuildRoot = (Join-Path $PSScriptRoot 'build\msvc'),
    [string] $VSInstallPath,
    [string] $CMakePath,

    [ValidatePattern('^\d+\.\d+\.\d+\.\d+$')]
    [string] $WindowsSdk = '10.0.26100.0',

    [ValidateRange(1, 64)]
    [int] $Jobs = 1,

    [switch] $OfficialTests
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false

$engineSource = Join-Path $EngineRoot 'cocos\CMakeLists.txt'
$officialSource = Join-Path $EngineRoot 'tests\cpp-tests\CMakeLists.txt'
if (-not (Test-Path -LiteralPath $engineSource -PathType Leaf) -or
    -not (Test-Path -LiteralPath $officialSource -PathType Leaf)) {
    throw "Cannot find the complete Cocos2d-x 3.17.2 distribution at $EngineRoot. Pass -EngineRoot with its extracted root."
}
$versionHeader = Join-Path $EngineRoot 'cocos\cocos2d.h'
if (-not (Select-String -LiteralPath $versionHeader -Pattern '^\s*#define\s+COCOS2D_VERSION\s+0x00031702\b' -Quiet)) {
    throw 'The engine at -EngineRoot must be Cocos2d-x 3.17.2.'
}
$EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).Path
$BuildRoot = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($BuildRoot)

if (-not $VSInstallPath) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) {
        throw 'vswhere.exe was not found. Pass -VSInstallPath for an existing Visual Studio 2026 or Build Tools 2026 installation.'
    }
    $instanceArgs = @('-latest', '-products', '*', '-version', '[18.0,19.0)',
                     '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath')
    $VSInstallPath = & $vswhere @instanceArgs
    if (-not $VSInstallPath) {
        throw 'Install the Desktop development with C++ workload in Visual Studio 2026 or Build Tools 2026.'
    }
}
$VSInstallPath = (Resolve-Path -LiteralPath $VSInstallPath).Path

if (-not $CMakePath) {
    $CMakePath = Join-Path $VSInstallPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
}
if (-not (Test-Path -LiteralPath $CMakePath -PathType Leaf)) {
    throw 'Install C++ CMake tools for Windows in Visual Studio or pass -CMakePath with CMake 4.2 or newer.'
}
$CMakePath = (Resolve-Path -LiteralPath $CMakePath).Path
$cmakeVersionLine = & $CMakePath --version | Select-Object -First 1
if ($LASTEXITCODE -ne 0 -or $cmakeVersionLine -notmatch '^cmake version (\d+\.\d+\.\d+)') {
    throw 'Could not determine the CMake version.'
}
if ([version] $Matches[1] -lt [version] '4.2.0') {
    throw "The Visual Studio 18 2026 generator requires CMake 4.2 or newer. Found $cmakeVersionLine."
}

$sourceDir = $PSScriptRoot
$buildDir = Join-Path $BuildRoot 'Environment'
if ($OfficialTests) {
    $sourceDir = (Resolve-Path -LiteralPath (Split-Path -Parent $officialSource)).Path
    $buildDir = Join-Path $BuildRoot 'Official'
    $target = 'cpp-tests'
}

$configureArgs = @(
    '-S', $sourceDir,
    '-B', $buildDir,
    '-G', 'Visual Studio 18 2026',
    '-A', 'Win32',
    '-T', 'v145,host=x64',
    "-DCMAKE_GENERATOR_INSTANCE:STRING=$VSInstallPath",
    "-DCMAKE_SYSTEM_VERSION:STRING=$WindowsSdk",
    '-DCMAKE_POLICY_VERSION_MINIMUM:STRING=3.5',
    '-DCMAKE_C_FLAGS_DEBUG:STRING=/Z7 /Od /Ob0 /MDd /RTC1',
    '-DCMAKE_CXX_FLAGS_DEBUG:STRING=/Z7 /Od /Ob0 /MDd /RTC1'
)
if (-not $OfficialTests) {
    $configureArgs += "-DCOCOS2DX_ROOT_PATH:PATH=$EngineRoot"
}

Write-Host "$cmakeVersionLine | MSVC v145 | SDK $WindowsSdk | Win32"
Write-Host "Configuring $target in $buildDir"
& $CMakePath @configureArgs
if ($LASTEXITCODE -ne 0) {
    throw "CMake configuration failed with exit code $LASTEXITCODE."
}

& $CMakePath --build $buildDir --config $Configuration --target $target --parallel $Jobs -- /nr:false
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE."
}
Write-Host "Build output: $buildDir"
