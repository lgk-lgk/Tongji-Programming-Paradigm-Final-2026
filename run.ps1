[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string] $Configuration = 'Release',

    [string] $BuildRoot = (Join-Path $PSScriptRoot 'build\msvc')
)

$ErrorActionPreference = 'Stop'
$directory = Join-Path $BuildRoot "Environment\run\$Configuration"
$program = Join-Path $directory 'CocosEnvironmentTest.exe'
if (-not (Test-Path -LiteralPath $program -PathType Leaf)) {
    throw "Executable is missing at $program. Build the selected configuration first."
}
if (-not (Test-Path -LiteralPath (Join-Path $directory 'Resources\heading.txt') -PathType Leaf)) {
    throw "The resource Resources\heading.txt is missing from $directory."
}
$program = (Resolve-Path -LiteralPath $program).Path
$start = New-Object System.Diagnostics.ProcessStartInfo
$start.FileName = $program
$start.WorkingDirectory = Split-Path -Parent $program
$start.UseShellExecute = $false
$process = [Diagnostics.Process]::Start($start)
Write-Host "Started $program (PID $($process.Id))"
try {
    $process.WaitForExit()
    if ($process.ExitCode -ne 0) {
        throw "CocosEnvironmentTest exited with code $($process.ExitCode)."
    }
} finally {
    $process.Dispose()
}
