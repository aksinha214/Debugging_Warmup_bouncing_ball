param(
    [Parameter(Mandatory = $true)]
    [ValidateNotNullOrEmpty()]
    [string]$BuildDir,

    [Parameter(Mandatory = $true)]
    [ValidateNotNullOrEmpty()]
    [string]$OutputDir
)

$ErrorActionPreference = 'Stop'

$resolvedBuild = Resolve-Path -LiteralPath $BuildDir -ErrorAction Stop
$buildRoot = $resolvedBuild.Path
if (-not (Test-Path -LiteralPath $buildRoot -PathType Container)) {
    throw "Build directory is not a folder: $buildRoot"
}

# Qt Creator normally writes BouncingBalls.html and its runtime files into
# the build directory. Search recursively to support target subfolders too.
$html = Get-ChildItem -LiteralPath $buildRoot -Filter 'BouncingBalls.html' -File -Recurse |
    Select-Object -First 1
if (-not $html) {
    $found = Get-ChildItem -LiteralPath $buildRoot -Filter '*.html' -File -Recurse |
        Select-Object -First 10 -ExpandProperty FullName
    $details = if ($found) { $found -join "`n" } else { '(no HTML files found)' }
    throw "Could not find BouncingBalls.html under '$buildRoot'. HTML files found:`n$details`nBuild the BouncingBalls target with the Qt WebAssembly kit first."
}

$runtimeDir = $html.Directory.FullName
$requiredFiles = @('BouncingBalls.html', 'BouncingBalls.js', 'BouncingBalls.wasm', 'qtloader.js')
foreach ($name in $requiredFiles) {
    $path = Join-Path $runtimeDir $name
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Required Qt WebAssembly runtime file is missing: $path`nCheck that the selected target is Qt 6.12.1 WebAssembly and build completed successfully."
    }
}

$out = [System.IO.Path]::GetFullPath($OutputDir)
if ($out.StartsWith($buildRoot, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "OutputDir must not be inside the Qt build directory. Choose a separate folder."
}
if (Test-Path -LiteralPath $out) {
    Remove-Item -LiteralPath $out -Recurse -Force
}
New-Item -ItemType Directory -Path $out -Force | Out-Null

# Copy generated web runtime files and optional local resources only. Do not
# publish CMake cache files, object files, static libraries, or executables.
$allowedExtensions = @('.html', '.js', '.wasm', '.data', '.json', '.png', '.svg', '.jpg', '.jpeg', '.css', '.woff', '.woff2', '.ttf', '.ico')
Get-ChildItem -LiteralPath $runtimeDir -File | Where-Object {
    $allowedExtensions -contains $_.Extension.ToLowerInvariant()
} | Copy-Item -Destination $out -Force

# Provide a predictable homepage while preserving the original Qt-generated
# BouncingBalls.html filename and its references to BouncingBalls.js/.wasm.
Copy-Item -LiteralPath (Join-Path $out 'BouncingBalls.html') -Destination (Join-Path $out 'index.html') -Force

$template = Join-Path $PSScriptRoot 'vercel.json'
if (-not (Test-Path -LiteralPath $template -PathType Leaf)) {
    throw "Vercel header configuration template is missing: $template"
}
Copy-Item -LiteralPath $template -Destination (Join-Path $out 'vercel.json') -Force

Write-Host ''
Write-Host 'Vercel upload folder prepared:' -ForegroundColor Green
Write-Host $out
Write-Host ''
Get-ChildItem -LiteralPath $out -File | Sort-Object Name | Select-Object Name, Length | Format-Table -AutoSize
Write-Host 'Next: upload THIS folder (not the C++ source folder) at https://vercel.com/drop.' -ForegroundColor Cyan
