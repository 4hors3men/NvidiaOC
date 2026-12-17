$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

Get-Process -Name "NvidiaOC" -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue

if (Test-Path "build") {
    Remove-Item -Recurse -Force "build"
}

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) {
    cmake -S . -B build -A x64
}

cmake --build build --config Release --parallel

New-Item -ItemType Directory -Force -Path "release" | Out-Null
Copy-Item -Force "build\Release\NvidiaOC.exe" "release\NvidiaOC.exe"
Copy-Item -Force "build\Release\vf_curve.dll" "release\vf_curve.dll"

Write-Host "Build v1.3.13 concluido em release\NvidiaOC.exe e release\vf_curve.dll"
