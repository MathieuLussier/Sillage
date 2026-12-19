param(
    [string]$Blender='C:\Program Files\Blender Foundation\Blender 5.1\blender.exe',
    [string]$UE='C:\Program Files\Epic Games\UE_5.9',
    [switch]$FromBlender,
    [switch]$VerifyOnly
)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($FromBlender -and $VerifyOnly){throw 'Incompatible modes'}
python -B Art/CheckFleet.py
if($FromBlender){
    python -B Art/PaintMotion.py
    foreach($name in 'HeroRigs','CreatureRigs'){
        & $Blender -b -t 2 --factory-startup --python-exit-code 1 -P "Art/$name.py"
    }
    python -B Art/MotionContacts.py
}
& $Blender -b Art/Sillage.blend -t 2 --python-exit-code 1 -P Art/Poses.py
& $Blender -b Art/HeroRigs.blend -t 2 --python-exit-code 1 -P Art/Poses.py
& $Blender -b Art/HeroRigs.blend -t 2 --python-exit-code 1 -P Art/HeroCheck.py
python -B Art/CreatureCheck.py
& pwsh -NoProfile -File Tools/Build.ps1 -Step Editor -UE $UE
function Invoke-MotionCommandlet([string]$Mode){
    & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Sillage.uproject" -run=SkyBake "-$Mode" -unattended -nop4 -NullRHI -nosound -stdout -NoSplash
}
if(!$VerifyOnly){Invoke-MotionCommandlet 'MotionOnly'}
Invoke-MotionCommandlet 'MotionCheck'
python -B QA/MotionMatrix.py
