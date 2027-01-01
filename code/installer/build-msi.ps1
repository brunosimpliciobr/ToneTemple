# Execute na pasta do projeto, depois de compilar:  powershell -ExecutionPolicy Bypass -File code\installer\build-msi.ps1
$ErrorActionPreference = "Stop"
$root = Resolve-Path "$PSScriptRoot\..\.."
$art  = "$root\build\ToneTemple_artefacts\Release"
if (-not (Test-Path "$art\Standalone\ToneTemple.exe")) { throw "Compile o projeto em Release antes de gerar o MSI." }

if (-not (Get-Command wix -ErrorAction SilentlyContinue)) { throw "WiX ausente. Rode: dotnet tool install --global wix --version 5.0.2" }
wix extension add -g WixToolset.UI.wixext/5.0.2
if ($LASTEXITCODE -ne 0) { throw "Falha ao instalar a extensao de interface do WiX." }

Push-Location $PSScriptRoot
wix build ToneTemple.wxs -arch x64 -culture pt-BR -ext WixToolset.UI.wixext -d "ArtefactsDir=$art" -o "$root\build\ToneTemple-0.1.0-x64.msi"
$code = $LASTEXITCODE
Pop-Location
if ($code -ne 0) { throw "Falha ao gerar o MSI." }
Write-Host "MSI criado em $root\build\ToneTemple-0.1.0-x64.msi"
