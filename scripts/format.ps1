[CmdletBinding()]
param([switch]$Fix)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$repository = Split-Path -Parent $PSScriptRoot
$clangFormat = Get-Command clang-format -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $clangFormat) {
    throw 'clang-format was not found in PATH. Install LLVM and reopen PowerShell.'
}

$extensions = @('.c', '.cc', '.cpp', '.cxx', '.c++', '.h', '.hh', '.hpp', '.hxx', '.h++', '.inl', '.ipp', '.tpp', '.ixx', '.cppm', '.ccm', '.cxxm', '.c++m')
$originalOutputEncoding = [Console]::OutputEncoding
try {
    [Console]::OutputEncoding = [Text.Encoding]::UTF8
    $fileList = git -C $repository ls-files --cached --others --exclude-standard --deduplicate -z
    $gitExitCode = $LASTEXITCODE
} finally {
    [Console]::OutputEncoding = $originalOutputEncoding
}
if ($gitExitCode -ne 0) {
    exit $gitExitCode
}

$sources = @(
    foreach ($relativePath in (($fileList -join "`n") -split "`0")) {
        if ([IO.Path]::GetExtension($relativePath) -in $extensions) {
            $source = Join-Path $repository $relativePath
            if (Test-Path -LiteralPath $source -PathType Leaf) {
                $source
            }
        }
    }
)

if ($sources.Count -eq 0) {
    Write-Output 'No C or C++ source files found.'
    exit 0
}

$config = Join-Path $repository '.clang-format'
$formatOptions = @("--style=file:$config")
if ($Fix) {
    $formatOptions += '-i'
} else {
    $formatOptions += '--dry-run', '--Werror'
}

$failed = $false
foreach ($source in $sources) {
    & $clangFormat.Source @formatOptions $source
    if ($LASTEXITCODE -ne 0) {
        $failed = $true
    }
}
if ($failed) {
    exit 1
}

$action = if ($Fix) { 'Formatted' } else { 'Checked' }
Write-Output "$action $($sources.Count) C and C++ files."
