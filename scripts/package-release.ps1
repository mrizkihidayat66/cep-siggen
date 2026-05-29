# ─── CEP-SigGen Release Packaging Script ─────────────────────────────────────
# Usage: .\scripts\package-release.ps1 [-Version "1.0.0"]
# Produces: release/cep-siggen-v1.0.0.zip

param(
    [string]$Version = "1.0.0"
)

$ErrorActionPreference = "Stop"

# Resolve project root from script location
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptDir

Write-Host "=== CEP-SigGen Release Packager v$Version ===" -ForegroundColor Cyan
Write-Host "Project root: $ProjectRoot"

# ─── Build x86 Release ───────────────────────────────────────────────────────
Write-Host "`n[1/4] Building x86 Release..." -ForegroundColor Yellow
cmake -B "$ProjectRoot\build\build-win\x86" -A Win32 -S "$ProjectRoot" | Out-Null
cmake --build "$ProjectRoot\build\build-win\x86" --config Release --target cep-siggen
if ($LASTEXITCODE -ne 0) { throw "x86 build failed" }

# ─── Build x64 Release ───────────────────────────────────────────────────────
Write-Host "[2/4] Building x64 Release..." -ForegroundColor Yellow
cmake -B "$ProjectRoot\build\build-win\x64" -A x64 -S "$ProjectRoot" | Out-Null
cmake --build "$ProjectRoot\build\build-win\x64" --config Release --target cep-siggen
if ($LASTEXITCODE -ne 0) { throw "x64 build failed" }

# ─── Run Tests ───────────────────────────────────────────────────────────────
Write-Host "[3/4] Running tests..." -ForegroundColor Yellow
Push-Location "$ProjectRoot\build\build-win\x86"
ctest -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "Tests failed" }
Pop-Location

# ─── Package ─────────────────────────────────────────────────────────────────
Write-Host "[4/4] Packaging release..." -ForegroundColor Yellow

$ReleaseDir = "$ProjectRoot\release"
$StagingDir = "$ReleaseDir\cep-siggen-v$Version"

# Clean previous
if (Test-Path $StagingDir) { Remove-Item -Recurse -Force $StagingDir }
New-Item -ItemType Directory -Path $StagingDir -Force | Out-Null
New-Item -ItemType Directory -Path "$StagingDir\x86" -Force | Out-Null
New-Item -ItemType Directory -Path "$StagingDir\x64" -Force | Out-Null

# Copy DLLs
Copy-Item "$ProjectRoot\build\bin\Release\cep-siggen_x86.dll" "$StagingDir\x86\"
Copy-Item "$ProjectRoot\build\bin\Release\cep-siggen_x64.dll" "$StagingDir\x64\"

# Copy config template
Copy-Item "$ProjectRoot\cep-siggen.ini.template" "$StagingDir\cep-siggen.ini"

# Copy README
Copy-Item "$ProjectRoot\README.md" "$StagingDir\"

# Create zip
$ZipPath = "$ReleaseDir\cep-siggen-v$Version.zip"
if (Test-Path $ZipPath) { Remove-Item $ZipPath }
Compress-Archive -Path "$StagingDir\*" -DestinationPath $ZipPath

Write-Host "`n=== Release package created ===" -ForegroundColor Green
Write-Host "  $ZipPath"
Write-Host ""
Write-Host "Contents:" -ForegroundColor Cyan
Write-Host "  x86/cep-siggen_x86.dll"
Write-Host "  x64/cep-siggen_x64.dll"
Write-Host "  cep-siggen.ini"
Write-Host "  README.md"
