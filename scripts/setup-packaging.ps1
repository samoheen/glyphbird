[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$wixVersion = '4.0.6'
$wixRoot = Join-Path (Split-Path -Parent $PSScriptRoot) 'build/nightly/tools/wix'
$wixExecutable = Join-Path $wixRoot 'wix.exe'

if (-not (Test-Path -LiteralPath $wixExecutable -PathType Leaf)) {
    dotnet tool install wix --tool-path $wixRoot --version $wixVersion --allow-roll-forward --source https://api.nuget.org/v3/index.json
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

$previousExtensions = $env:WIX_EXTENSIONS
try {
    $env:WIX_EXTENSIONS = $wixRoot
    $extensions = & $wixExecutable extension list --global
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
    $uiExtension = "WixToolset.UI.wixext/$wixVersion"
    if (-not ($extensions -match "^WixToolset\.UI\.wixext\s+$([regex]::Escape($wixVersion))$")) {
        & $wixExecutable extension add --global $uiExtension
        if ($LASTEXITCODE -ne 0) {
            exit $LASTEXITCODE
        }
    }
} finally {
    $env:WIX_EXTENSIONS = $previousExtensions
}
