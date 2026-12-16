[CmdletBinding()]
param(
    [string] $BuildRoot = (Join-Path $PSScriptRoot 'build\msvc'),
    [string] $EngineRoot = (Join-Path $PSScriptRoot '..\Engines\cocos2d-x-3.17.2'),
    [string] $OutputRoot = (Join-Path $PSScriptRoot 'dist'),
    [string] $RuntimeDirectory
)

$ErrorActionPreference = 'Stop'
$built = Join-Path $BuildRoot 'Environment\game\Release'
$fontDir = Join-Path $built 'Resources\Fonts'
if (-not (Test-Path -LiteralPath (Join-Path $built 'KitchenRush.exe') -PathType Leaf) -or
    -not (Test-Path -LiteralPath (Join-Path $fontDir 'NotoSansCJKsc-Regular.otf') -PathType Leaf)) {
    throw 'Build KitchenRush with .\build.ps1 -Target KitchenRush -Configuration Release first.'
}

if (-not $RuntimeDirectory) {
    $programFilesX86 = [Environment]::GetEnvironmentVariable('ProgramFiles(x86)')
    $vswhere = Join-Path $programFilesX86 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vsArgs = @('-latest', '-products', '*', '-version', '[18.0,19.0)',
                '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath')
    $visualStudio = & $vswhere @vsArgs
    if (-not $visualStudio) {
        throw 'Pass -RuntimeDirectory with the installed Visual Studio x86 Microsoft.VC145.CRT folder.'
    }
    $redist = Join-Path $visualStudio 'VC\Redist\MSVC'
    $RuntimeDirectory = Get-ChildItem -LiteralPath $redist -Directory |
        Where-Object Name -Match '^\d+\.\d+\.\d+$' | Sort-Object { [version] $_.Name } -Descending |
        ForEach-Object { Join-Path $_.FullName 'x86\Microsoft.VC145.CRT' } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Container } | Select-Object -First 1
    if (-not $RuntimeDirectory) {
        throw 'The Visual Studio x86 Microsoft.VC145.CRT redistributable was not found.'
    }
}

$revision = & git -C $PSScriptRoot rev-parse --short HEAD
if ($LASTEXITCODE -ne 0) { throw 'Cannot identify the release source revision.' }

$name = "KitchenRush-Win32-Release-$revision"
if ((Test-Path -LiteralPath (Join-Path $OutputRoot $name)) -or
    (Test-Path -LiteralPath (Join-Path $OutputRoot "$name.zip"))) {
    $name += '-' + [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmssfff')
}
$directory = Join-Path $OutputRoot $name
$zipFile = Join-Path $OutputRoot "$name.zip"
$noticeDir = Join-Path $EngineRoot 'licenses'
$runtimeFiles = @('msvcp140.dll', 'vcruntime140.dll')
$gameFiles = @('KitchenRush.exe', 'glew32.dll', 'zlib1.dll')
foreach ($file in $runtimeFiles) {
    if (-not (Test-Path -LiteralPath (Join-Path $RuntimeDirectory $file) -PathType Leaf)) {
        throw "Cannot find the Microsoft x86 redistributable $file in $RuntimeDirectory."
    }
}
foreach ($file in $gameFiles) {
    if (-not (Test-Path -LiteralPath (Join-Path $built $file) -PathType Leaf)) {
        throw "Cannot find $file in $built."
    }
}
if (-not (Test-Path -LiteralPath $noticeDir -PathType Container)) {
    throw "Cannot find the engine's original notices in $noticeDir."
}

New-Item -ItemType Directory -Path $OutputRoot -Force | Out-Null
# A new revision has its own folder and leaves older packages available.
New-Item -ItemType Directory -Path $directory | Out-Null
$resources = (New-Item -ItemType Directory -Path (Join-Path $directory 'Resources')).FullName
$licenses = (New-Item -ItemType Directory -Path (Join-Path $directory 'licenses')).FullName

foreach ($file in $gameFiles) {
    Copy-Item -LiteralPath (Join-Path $built $file) -Destination $directory
}
foreach ($file in $runtimeFiles) {
    Copy-Item -LiteralPath (Join-Path $RuntimeDirectory $file) -Destination $directory
}
Copy-Item -LiteralPath $fontDir -Destination $resources -Recurse
Copy-Item -LiteralPath $noticeDir -Destination (Join-Path $licenses 'Cocos2d-x') -Recurse
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'ThirdParty\Notices') -Destination (Join-Path $licenses 'Supplemental') -Recurse
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Docs\ASSET_LICENSES.md') -Destination $licenses
$guide = @"
《今晚不打烊》Kitchen Rush

解压后双击 KitchenRush.exe。请保留同目录的 DLL 和 Resources。
需要 Windows 10/11（可运行 x86 程序）及支持 OpenGL 的显卡驱动。

WASD 或方向键移动。按 E 与正前方工位交互。Esc 暂停或继续。
先取空盘放到装盘台，再取料、加工、装盘并在出餐口交付。
鸡肉先切配，入加热台后 5 秒成熟，再过 4 秒烧焦。
选关页可开启连击奖励。开启前按基础分计算。
正式构建使用 Cocos2d-x 3.17.2，Win32 Release。源码版本 $revision。
"@
$guide | Set-Content -LiteralPath (Join-Path $directory 'PLAY.txt') -Encoding utf8
Compress-Archive -LiteralPath $directory -DestinationPath $zipFile -CompressionLevel Optimal
Write-Output (Resolve-Path -LiteralPath $zipFile).Path
