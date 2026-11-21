# Builds docs/StixMaster-Manual.pdf from docs/manual/manual.html with Microsoft Edge (headless), after fresh
# screenshots from ui_snapshot. Needs a build configured with -DSTIXMASTER_BUILD_SNAPSHOT=ON.
#   powershell -File tools\build_manual.ps1            screenshots and PDF
#   powershell -File tools\build_manual.ps1 -NoShots   PDF only
param([switch]$NoShots)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
$manual = Join-Path $repo 'docs\manual'
$pdf = Join-Path $repo 'docs\StixMaster-Manual.pdf'

function ConvertTo-Jpeg ($png) {
    Add-Type -AssemblyName System.Drawing
    $enc = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
    $p = New-Object System.Drawing.Imaging.EncoderParameters 1
    $p.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality, [long]88)
    $full = (Resolve-Path $png).Path
    $im = [System.Drawing.Image]::FromFile($full); $im.Save(($full -replace '\.png$', '.jpg'), $enc, $p); $im.Dispose()
    Remove-Item $full
}

if (-not $NoShots) {
    $snap = Join-Path $repo 'build\ui_snapshot_artefacts\Release\ui_snapshot.exe'
    if (-not (Test-Path $snap)) { throw "ui_snapshot not built: cmake -B build -DSTIXMASTER_BUILD_SNAPSHOT=ON, then build" }
    Push-Location (Join-Path $manual 'shots')
    foreach ($scene in 'default', 'grid', 'settings') { & $snap "$scene.png" $scene 2.0 | Out-Null; ConvertTo-Jpeg "$scene.png" }
    Pop-Location
}

$edge = @("${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $edge) { throw 'Microsoft Edge not found' }
$profile = Join-Path $env:TEMP 'stixmaster-manual-edge'
$url = 'file:///' + ((Join-Path $manual 'manual.html') -replace '\\', '/')
Start-Process $edge -Wait -ArgumentList '--headless=new', '--disable-gpu', '--no-pdf-header-footer', "--user-data-dir=$profile", "--print-to-pdf=$pdf", $url
if (-not (Test-Path $pdf)) { throw 'no PDF written' }
Write-Host "wrote $pdf ($([math]::Round((Get-Item $pdf).Length / 1KB)) KB)"
