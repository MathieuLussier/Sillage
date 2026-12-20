param([string]$Suite="Ossuary",[string]$Source="Source/Sillage",[string]$ArgsTest="",[switch]$ShippingMath)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -version '[17.0,18.0)' -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$tools=Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$path="Local/Check$Suite"
$math='/O2'
if($ShippingMath){
    # Match the Windows Shipping compiler instead of assuming that the
    # standalone precise and optimized floating point traces are identical.
    $path+='Shipping'
    $math='/Ox /Oi /Ob2 /Ot /Gy /MD /fp:fast'
}
[void](New-Item -ItemType Directory -Force $path)
# Keep the conventional binary path available for review. A concurrent run
# of the same suite builds separately so its .obj and .exe cannot collide.
$lockFile=Join-Path $PWD "$path/build.lock"
$guard=$null
try {
    try { $guard=[IO.File]::Open($lockFile,'OpenOrCreate','ReadWrite','None') }
    catch [IO.IOException] {
        $path="$path/$PID"
        [void](New-Item -ItemType Directory -Force $path)
    }
    cmd.exe /d /c "call `"$tools`" > nul && cl /nologo $math /std:c++20 /utf-8 /EHsc /W4 /WX /I `"$Source`" /Fo:$path/ /Fe:$path/$Suite.exe QA/$Suite.cpp"
    if($LASTEXITCODE){throw 'Compile'}
    if($ArgsTest){ & "$path/$Suite.exe" $ArgsTest }else{ & "$path/$Suite.exe" }
    if($LASTEXITCODE){throw 'Failed'}
} finally {
    if($guard){$guard.Dispose()}
}
