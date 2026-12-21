# Rejoue le test général sur une copie du carnet, au seul point
# d'entrée de la reprise. La navigation d'interface de ce test est forcée.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Root,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Case,
    [ValidateRange(0,4)][int[]]$Act=@(1,2,3,4)
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($PSVersionTable.PSVersion.Major -lt 7 -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'Profil isolé et PowerShell 7 requis.'}
$base=(Resolve-Path -LiteralPath $Root).Path
$legacy=$Act.Count -eq 1 -and $Act[0] -eq 0
$editor=$base -eq $PWD.Path
$homeCase=Join-Path $PWD "Local/Phase6/Coupures/$Case"
$prefix=''
if(!$legacy){
    if(!$editor){throw 'Les quatre coupures historiques demandent le module Editor11.'}
    $exe='F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $moduleHash=(Get-FileHash -LiteralPath Binaries/Win64/UnrealEditor-Sillage.dll).Hash
    $editor11=(Get-Content -LiteralPath 'QA/Results/2.0.0-alpha.26/Modules.json' -Raw | ConvertFrom-Json).Editor11
    if($moduleHash -cne $editor11){throw 'Étude limitée à Editor11.'}
    $prefix='"'+$base+'\Sillage.uproject" -game -ArcPreview -ChapterStage=12 '
}else{
    if(Test-Path -LiteralPath $homeCase){throw 'La comparaison v28 vers v29 exige deux copies neuves.'}
    if($editor){
        . "$PSScriptRoot/EditorStudy.ps1"
    }else{
        python -B Astra/astra.py paquet $base
        if($LASTEXITCODE){throw 'Révision du lanceur non vérifiée.'}
        $exe=Join-Path $base 'Sillage.exe'
    }
}
foreach($chapter in $Act){
    $user=Join-Path $homeCase "Act$chapter"
    $pre=python -B QA/JourneyRecovery.py $Case $chapter prepare
    if($LASTEXITCODE){throw "Préparation interrompue, acte $chapter"}
    $pre|Set-Content -LiteralPath "$user/Avant.json" -Encoding utf8NoBOM
    if(!$legacy){
        $moduleHash|Set-Content -LiteralPath "$user/Editor11.sha"
    }elseif($editor){
        $study=New-SillageEditorStudy -ProjectRoot $base -Study 'Legacy28' -ProfileRoot $homeCase
        $exe=$study.Launcher
        $prefix=$study.Prefix
    }else{
        python -B QA/ChapterPackage.py $base --record "$user/Windows.json"
        if($LASTEXITCODE){throw 'Paquet à vérifier.'}
    }
    $line=$prefix+'-SkyTest -windowed -ForceRes -ResX=1600 -ResY=900 -RenderOffscreen -nosound -nosplash -unattended -nop4 -corelimit=4 -UserDir="'+$user+'" -abslog="'+$user+'\UE.log"'
    $proc=Start-Process -FilePath $exe -ArgumentList $line -WorkingDirectory $base -WindowStyle Hidden -PassThru
    if($legacy -and $editor){Wait-SillageEditorStartup $proc "$user/UE.log"}
    if(!$proc.WaitForExit(240000)){
        if(!$proc.HasExited){$proc.Kill($true);$proc.WaitForExit()}
        throw "Délai de reprise, acte $chapter"
    }
    Get-Content -LiteralPath "$user/Saved/BancEssai/run.log" |Where-Object {$_ -match '^(OPEN |PLAY |FAIL |DONE )'}
    if($proc.ExitCode){throw "Processus interrompu, acte $chapter"}
    if($legacy){
        if($editor){Assert-SillageEditorStudy $study}else{
            python -B QA/ChapterPackage.py $base --compare "$user/Windows.json"
            if($LASTEXITCODE){throw 'Paquet différent de celui du départ.'}
        }
    }
    $post=python -B QA/JourneyRecovery.py $Case $chapter check
    if($LASTEXITCODE){throw "Reprise non vérifiée, acte $chapter"}
    $post |Set-Content -LiteralPath "$user/Apres.json" -Encoding utf8NoBOM
    $report=$post|ConvertFrom-Json
    if(!$chapter){Write-Output "Migration v28, autre partie inchangée $($report.secondUnmodified)";continue}
    Write-Output "Acte $chapter · reprise $($report.recovered), $($report.last.finds) pièces, $($report.choices) choix, $($report.last.profile[1]) fin."
}
