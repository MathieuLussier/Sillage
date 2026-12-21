# The historical controller requires the hand, class and profile made by
# SkyPendingSave. Never use SkyPendingLoad to drive a different snapshot.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Root,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Case,
    [switch]$Editor,
    [switch]$UseSuspendedCopy
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($PSVersionTable.PSVersion.Major -lt 7 -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'Profil isolé et PowerShell 7 requis.'}
$base=(Resolve-Path -LiteralPath $Root).Path
$homePair=Join-Path $PWD "Local/Phase6/Journey/Offre-$Case"
if($UseSuspendedCopy){
    if(!$Editor -or (Test-Path -LiteralPath "$homePair/Load") -or !(Test-Path -LiteralPath "$homePair/Save/Build.json")){
        throw 'Une première session isolée sans retour est requise.'
    }
}elseif(Test-Path -LiteralPath $homePair){throw 'Conserver les deux sessions précédentes.'}
$prefix=''
$published=[int]([regex]::Match((Get-Content Source/Sillage/Campaign.h -Raw),'int PublishedChapterStage=(\d+);').Groups[1].Value)
if($published -lt 1 -or $published -gt 12){throw 'Catalogue indéterminé.'}
$expected=((Get-Content Config/DefaultGame.ini | Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=','')
if(!$Editor){
    python -B Astra/astra.py paquet $base
    if($LASTEXITCODE){throw 'Paquet non vérifié.'}
    $exe=Join-Path $base 'Sillage.exe'
    if(!$expected -or (Get-Item -LiteralPath $exe).VersionInfo.ProductVersion -ne $expected){throw 'Version du lanceur.'}
}else{
    . "$PSScriptRoot/EditorStudy.ps1"
}
$steps=@('Save','Load')
if($UseSuspendedCopy){
    $before=Get-Content -Raw -LiteralPath "$homePair/Save/Build.json"|ConvertFrom-Json
    if(!$before.editor -or $before.study -cne 'PendingSave'){throw 'Session non reconnue.'}
    $sha=$before.sha256
    python -B QA/PendingPair.py $Case Save
    if($LASTEXITCODE){throw 'État de départ non vérifié.'}
    $expectedOffer=Get-Content -LiteralPath "$homePair/Save/Saved/BancEssai/run.log"|Where-Object {$_ -match '^OFFER seed=5849 '}
    $steps=@('Load')
}else{
    [void](New-Item -ItemType Directory -Path $homePair)
}
foreach($stage in $steps){
    $studyPath=(New-Item -ItemType Directory -Path "$homePair/$stage").FullName
    $bench=Join-Path $studyPath 'Saved/BancEssai'
    $engineLog=Join-Path $studyPath 'UE.log'
    $inputs=[ordered]@{}
    $package=''
    if($Editor){
        $study=New-SillageEditorStudy -ProjectRoot $base -Study "Pending$stage" -ProfileRoot $studyPath
        $exe=$study.Launcher
        $prefix=$study.Prefix
        if($stage -eq 'Save'){$sha=$study.Hash}
        elseif($sha -cne $study.Hash){throw 'Changement de module entre les essais.'}
    }else{
        $image=(Get-FileHash -LiteralPath "$base/Sillage/Binaries/Win64/Sillage-Win64-Shipping.exe").Hash
        $package=python -B QA/ChapterPackage.py $base --record "$studyPath/Windows.json"
        if($LASTEXITCODE -or $package -cnotmatch '^[A-F0-9]{64}$'){throw 'Empreinte Windows absente.'}
        if($stage -eq 'Save'){$sha=$image;$original=$package}
        elseif($sha -cne $image -or $original -cne $package){throw 'Paquet différent à la reprise.'}
    }
    if($stage -eq 'Load'){
        [void](New-Item -ItemType Directory -Path $bench)
        foreach($file in 'A.sav','B.sav','Talents.sav','Interface.sav','Graphics.txt','Name.txt'){
            $source=Join-Path $homePair "Save/Saved/BancEssai/$file"
            if([IO.File]::Exists($source)){
                $copy=Join-Path $bench $file
                [IO.File]::Copy($source,$copy,$false)
                $inputs[$file]=(Get-FileHash -LiteralPath $copy).Hash.ToLowerInvariant()
                if((Get-FileHash -LiteralPath $source).Hash -ne $inputs[$file]){throw "Copie altérée $file"}
            }
        }
    }
    $flags=$prefix+"-SkyTest -SkyPending$stage -ResX=1280 -ResY=720 -windowed -ForceRes -RenderOffscreen -nosound -nosplash -unattended -nop4"+
           ' -UserDir="'+$studyPath+'" -abslog="'+$engineLog+'"'
    $child=Start-Process -FilePath $exe -WorkingDirectory $base -ArgumentList $flags -WindowStyle Hidden -PassThru
    if($Editor){Wait-SillageEditorStartup $child $engineLog}
    if(!$child.WaitForExit(150000)){
        if(!$child.HasExited){$child.Kill($true);$child.WaitForExit()}
        throw "Expiration de Pending$stage PID $($child.Id)"
    }
    if($Editor){Assert-SillageEditorStudy $study}else{
        $check=python -B QA/ChapterPackage.py $base --compare "$studyPath/Windows.json"
        if($LASTEXITCODE -or $package -cne $check){throw 'Paquet modifié pendant le test.'}
    }
    $rows=Get-Content -LiteralPath "$bench/run.log"
    $rows
    if($child.ExitCode -or ($rows -match '^FAIL ') -or @($rows -match '^DONE .*failed=0$').Count -ne 1){throw "Échec Pending$stage"}
    $offer=@($rows -match '^OFFER seed=5849 ')
    if($offer.Count -ne 1){throw 'Offre absente ou répétée.'}
    if($stage -eq 'Save'){$expectedOffer=$offer[0]}
    elseif($offer[0] -cne $expectedOffer){throw 'Choix, contrôle ou pouvoir altéré au redémarrage.'}
    $view=if($stage -eq 'Load'){(Get-FileHash -LiteralPath "$bench/restored.png").Hash}else{''}
    [ordered]@{mode=$stage;editor=$Editor.IsPresent;module=$sha;stage=$published;version=$expected;package=$package;
        exit=$child.ExitCode;log=(Get-FileHash -LiteralPath "$bench/run.log").Hash;inputs=$inputs;view=$view} |
        ConvertTo-Json -Depth 3 |Set-Content -LiteralPath "$studyPath/Session.json" -Encoding utf8NoBOM
    python -B QA/PendingPair.py $Case $stage
    if($LASTEXITCODE){throw 'Relecture des carnets.'}
}
