# Converts the six downloaded skybox face images (JPEG data with .png names in
# skyboxpics/) into real PNG files for the in-engine PNG loader.
# Run from the repository root:  powershell -File BikiniBottom/tools/convert_skybox.ps1
Add-Type -AssemblyName System.Drawing

$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$src = Join-Path $root 'skyboxpics'
$dst = Join-Path $root 'BikiniBottom\assets\textures\skybox'
New-Item -ItemType Directory -Force $dst | Out-Null

foreach ($face in @('px', 'nx', 'py', 'ny', 'pz', 'nz')) {
    $input = Join-Path $src "$face.png"
    if (-not (Test-Path $input)) { throw "Missing skybox face: $input" }
    $image = [System.Drawing.Image]::FromFile($input)
    try {
        $image.Save((Join-Path $dst "$face.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $image.Dispose()
    }
}
Write-Host "Converted 6 skybox faces to $dst"
