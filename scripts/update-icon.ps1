# Regenerates the embedded Windows icon using ImageMagick.
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$imageMagick = Get-Command magick -CommandType Application
$scratch = [IO.Directory]::CreateDirectory(
    (Join-Path ([IO.Path]::GetTempPath()) ('glyphbird-icon-' + [guid]::NewGuid().ToString('N')))
)
$frames = @()

try {
    foreach ($size in 16, 20, 24, 32, 40, 48, 64, 256) {
        $frame = Join-Path $scratch.FullName "$size.png"
        $frames += $frame

        if ($size -eq 256) {
            $source = Join-Path $repoRoot 'static/img/glyphbird-icon.svg'
            $padding = 16
            $artSize = $size - 2 * $padding
            & $imageMagick.Source -background none -density 96 $source `
                -trim +repage -filter Box -resize "${artSize}x${artSize}" `
                -gravity center -extent "${size}x${size}" "PNG32:$frame"
        } else {
            $source = Join-Path $repoRoot "static/img/windows/glyphbird-$size.svg"
            # Render the entire optical master to preserve its pixel alignment and margins.
            & $imageMagick.Source -background none -density 768 $source `
                -filter Box -resize "${size}x${size}" "PNG32:$frame"
        }
        if ($LASTEXITCODE -ne 0) {
            throw "ImageMagick could not render the ${size}px frame."
        }
    }

    $output = Join-Path $repoRoot 'src/resources/glyphbird.ico'
    & $imageMagick.Source @frames $output
    if ($LASTEXITCODE -ne 0) {
        throw 'ImageMagick could not create the Windows icon.'
    }
} finally {
    foreach ($frame in $frames) {
        [IO.File]::Delete($frame)
    }
    $scratch.Delete()
}
