# Run the Win32 Scintilla SurfaceFactory test with Visual Leak Detector.
# Build first (CMake option SCINTILLA_SURFACE_FACTORY_D2D=OFF -> macro undefined -> built-in GDI,
#              =ON -> macro defined -> built-in D2D; -D...=0 does NOT select GDI):
#   cmake -S . -B build-vld -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Debug -DSCINTILLA_SURFACE_FACTORY_D2D=OFF
#   cmake --build build-vld --config Debug --target ScintillaSurfaceLeakTest
param(
    [string]$Exe = "$PSScriptRoot\..\..\..\build-vld\bin\Debug\ScintillaSurfaceLeakTest.exe",
    [string]$VldBin = "C:\Program Files (x86)\Visual Leak Detector\bin\Win64"
)

$ErrorActionPreference = "Stop"
if (-not (Test-Path $Exe)) {
    throw "Test executable not found: $Exe"
}
if (-not (Test-Path (Join-Path $VldBin "vld_x64.dll"))) {
    throw "VLD x64 runtime not found: $VldBin"
}

$env:PATH = "$VldBin;$env:PATH"
$workDir = Split-Path -Parent $Exe
$report = Join-Path $workDir "scintilla_surface_vld_report.txt"
if (Test-Path $report) {
    Remove-Item $report -Force
}

Push-Location $workDir
try {
    & $Exe
    $testExit = $LASTEXITCODE
} finally {
    Pop-Location
}
if ($testExit -ne 0) {
    throw "Surface test failed with exit code $testExit"
}
if (-not (Test-Path $report)) {
    throw "VLD report was not generated: $report"
}

$content = Get-Content $report -Raw
if ($content -match "No memory leaks detected") {
    Write-Output "VLD: PASS (0 leaks), report: $report"
    exit 0
}
Write-Output "VLD: FAIL, report: $report"
exit 1
