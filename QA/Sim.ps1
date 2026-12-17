param([int]$LongSeconds=7200)
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs= & $vswhere -version '[17.0,18.0)' -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Visual Studio 2022 C++ introuvable' }
    New-Item -ItemType Directory -Force Local/SimCpp | Out-Null
    $tools=Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
    cmd.exe /d /c "call `"$tools`" > nul && cl /nologo /O2 /std:c++20 /utf-8 /EHsc /W4 /WX /I Source\Sillage /Fo:Local\SimCpp\ /Fe:Local\SimCpp\SimTest.exe Source\Sillage\Flight.cpp QA\SimTest.cpp"
    if ($LASTEXITCODE) { throw 'Échec de compilation' }
    & .\Local\SimCpp\SimTest.exe | Tee-Object -FilePath Local/SimCpp/normal.txt
    if ($LASTEXITCODE) { throw 'Échec des contrôles' }
    if ($LongSeconds -gt 0) {
        & .\Local\SimCpp\SimTest.exe $LongSeconds | Tee-Object -FilePath Local/SimCpp/stress.txt
        if ($LASTEXITCODE) { throw 'Échec du test prolongé' }
    }
} finally { Pop-Location }
