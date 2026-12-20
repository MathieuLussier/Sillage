param(
    [string]$Blender='C:\Program Files\Blender Foundation\Blender 5.1\blender.exe',
    [string]$UE='C:\Program Files\Epic Games\UE_5.9',
    [switch]$FromBlender,
    [switch]$VerifyOnly,
    [switch]$HeroesOnly,
    [switch]$Rebake,
    [ValidateRange(0,8)][int[]]$Hero=(0..8)
)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if(($FromBlender -or $Rebake) -and $VerifyOnly){throw 'Incompatible modes'}
if($PSBoundParameters.ContainsKey('Hero') -and !$HeroesOnly){throw 'Use -HeroesOnly with -Hero'}
if(!$Hero.Count){throw 'Empty hero selection'}
$heroMask=0
$stage=Join-Path $PWD ('Local/Motion/'+[guid]::NewGuid().ToString('N'))
$factory=@('-b','--factory-startup','--disable-autoexec','-t','2','--python-exit-code','1')
if($FromBlender){
    # Ouvrir les scènes livrées, sans jamais écraser un .blend ni exporter
    # une scène de travail incomplète directement dans Content.
    & $Blender @factory -P Art/HeroExport.py -- $stage --portraits Final --heroes @Hero
    & $Blender @factory -P Art/HeroAudit.py -- $stage "$stage/Verification" --heroes @Hero
    if($Hero -contains 2){& $Blender @factory -P Art/BowAudit.py -- $stage}
    python -X utf8 -B Art/HeroBank.py --apply $stage --heroes @Hero
}else{
    [void](New-Item -ItemType Directory -Path $stage)
    & $Blender @factory -P Art/HeroAudit.py -- $PWD.Path "$stage/Verification" --heroes @Hero
    if($Hero -contains 2){& $Blender @factory -P Art/BowAudit.py}
}
python -X utf8 -B Art/HeroBank.py --heroes @Hero
if(!$HeroesOnly){
    python -B Art/CheckFleet.py
    if($FromBlender){
        python -B Art/PaintMotion.py
        & $Blender @factory -P Art/CreatureRigs.py
        python -B Art/MotionContacts.py --creatures
    }
    # HeroAudit contrôle déjà les contacts et les poses des neuf sources actives.
    python -B Art/CreatureCheck.py
}
& pwsh -NoProfile -File Tools/Build.ps1 -Step Editor -UE $UE
function Invoke-MotionCommandlet([string]$Mode){
    $log=Join-Path $stage "$Mode.log"
    & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Sillage.uproject" -run=SkyBake "-$Mode" "-HeroMask=$heroMask" -unattended -nop4 -NullRHI -nosound -stdout -NoSplash *> $log
}
$receiptOptions=@()
if(!$VerifyOnly){
    $plan=@()
    if(!$HeroesOnly -or $Rebake){$plan+='--rebuild'}
    python -X utf8 -B Art/HeroBank.py --plan-bake $stage @plan --heroes @Hero
    $heroMask=[int](Get-Content -LiteralPath "$stage/HeroMask.txt")
    if($heroMask){$receiptOptions+='--record'}
    if(!$HeroesOnly){Invoke-MotionCommandlet 'MotionOnly'}
    elseif($heroMask){Invoke-MotionCommandlet 'HeroesOnly'}
}
Invoke-MotionCommandlet 'MotionCheck'
python -X utf8 -B QA/MotionReadback.py "$stage/MotionCheck.log" @receiptOptions
python -X utf8 -B Art/HeroBank.py --check-bake --heroes @Hero
"Preuves $stage"
if(!$VerifyOnly){python -X utf8 -B QA/MotionMatrix.py}
