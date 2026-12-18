param([string]$Suite="Ossuary",[string]$Source="Source/Sillage",[string]$ArgsTest="")
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -version '[17.0,18.0)' -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$tools=Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$path="Local/Check$Suite"
[void](New-Item -ItemType Directory -Force $path)
cmd.exe /d /c "call `"$tools`" > nul && cl /nologo /O2 /std:c++20 /utf-8 /EHsc /W4 /WX /I `"$Source`" /Fo:$path/ /Fe:$path/$Suite.exe QA/$Suite.cpp"
if($LASTEXITCODE){throw 'Compile'}
if($ArgsTest){ & "$path/$Suite.exe" $ArgsTest }else{ & "$path/$Suite.exe" }
if($LASTEXITCODE){throw 'Failed'}
