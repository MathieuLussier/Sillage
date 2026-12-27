# A camera rehearsal, separate from the menu-to-victory campaign.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Root,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Case,
    [ValidateRange(0,12)][int]$Stage=0,
    [ValidateSet('One','Classic','Sample','Others','All','New')][string]$Selection='One',
    [ValidateSet('None','Attack','Local')][string]$Drill='None',
    [ValidateRange(0,3)][int]$View=0,[switch]$ChapterAudio,[switch]$Editor,[switch]$LegacyMotion,[switch]$NoOcclusion,
    [switch]$MemoryCache
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($PSVersionTable.PSVersion.Major -lt 7 -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'PowerShell 7 et profil de banc local exigés.'}
$base=(Resolve-Path -LiteralPath $Root).Path
$prefix=''
if($MemoryCache -and !$Editor){throw 'Le cache mémoire de compilation est réservé au mode éditeur.'}
$version=(Get-Content Config/DefaultGame.ini|Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=',''
$catalogue=[int]([regex]::Match((Get-Content Source/Sillage/Campaign.h -Raw),'int PublishedChapterStage=(\d+);').Groups[1].Value)
if($Editor){
    if($base -ne $PWD.Path){throw 'Utiliser la racine du projet pour la prise en éditeur.'}
    $exe='F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $runner=Join-Path $base 'Binaries/Win64/UnrealEditor-Sillage.dll'
    $prefix='"'+$base+'\Sillage.uproject" -game '
    if($MemoryCache){$prefix+='-DDC-ForceMemoryCache '}
    if($Stage){$prefix+='-ArcPreview '}
    if($Stage){
        if($Stage -lt $catalogue){throw 'Catalogue antérieur au module.'}
        $catalogue=$Stage
        $prefix+="-ChapterStage=$Stage "
    }
}else{
    if($Stage){throw 'Impossible de changer le catalogue du paquet Windows.'}
    python -B Astra/astra.py paquet $base
    if($LASTEXITCODE){throw 'Lanceur non identifié.'}
    $exe=Join-Path $base 'Sillage.exe'
    $runner=Join-Path $base 'Sillage/Binaries/Win64/Sillage-Win64-Shipping.exe'
    if((Get-Item -LiteralPath $exe).VersionInfo.ProductVersion -ne $version){throw 'Version Windows différente des sources.'}
}
$exercise=0
if($Drill -eq 'Attack'){
    if($Selection -ne 'Classic'){throw 'Les cinq attaques demandent la prise Classic.'}
    $exercise=1
}
if($Drill -eq 'Local'){
    if($Selection -notin 'Sample','Classic'){throw 'Utiliser une région par couple de référence.'}
    $exercise=2
}
if($exercise){$prefix+="-Exercise6=$exercise "}
if($ChapterAudio){$prefix+='-ChapterAudio '}
if($LegacyMotion){$prefix+='-LegacyMotion '}
if($NoOcclusion){
    if(!$Editor -or $Selection -ne 'One'){throw 'Diagnostic réservé à une prise isolée en éditeur.'}
    $prefix+='-ExecCmds="r.AllowOcclusionQueries 0,r.HZBOcclusion 0" '
}
$pairs=python -B QA/ChapterViews.py --select $Selection --stage $catalogue
if($LASTEXITCODE -or $pairs -notmatch '^[1-4]\.[1-9]\d*(\+[1-4]\.[1-9]\d*)*$'){throw 'Sélection vide ou incompatible.'}
$home6=Join-Path $PWD "Local/Phase6/Scenes/$Case"
if(Test-Path -LiteralPath $home6){throw 'Conserver cette prise, choisir un dossier neuf.'}
$proof=Join-Path $home6 'Saved/BancEssai'
New-Item -ItemType Directory -Path $proof|Out-Null
$lang=if($View -in 1,3){'en'}else{'fr'}
$line=$prefix+"-SkyTest -ChapterScene -View6=$View -Pairs6=$pairs -SkyLang=$lang -windowed -ForceRes -ResX=1600 -ResY=900 -RenderOffscreen -nosound -nosplash -unattended -nop4 -corelimit=5"+' -UserDir="'+$home6+'" -abslog="'+$home6+'\UE.log"'
$hash=(Get-FileHash -LiteralPath $runner).Hash
[ordered]@{version=$version;editor=$Editor.IsPresent;legacy=$LegacyMotion.IsPresent;stage=$catalogue;override=$Stage;
    view=$View;exercise=$exercise;noOcclusion=$NoOcclusion.IsPresent;hash=$hash;pairs=$pairs;selection=$Selection;lang=$lang} |
    ConvertTo-Json|Set-Content -LiteralPath "$home6/Module.json" -Encoding utf8NoBOM
if(!$Editor){
    python -B QA/ChapterPackage.py $base --record "$home6/Windows.json"
    if($LASTEXITCODE){throw 'Paquet de preuve non identifié.'}
}
$proc=Start-Process -FilePath $exe -ArgumentList $line -WorkingDirectory $base -WindowStyle Hidden -PassThru
if($Editor){
    . "$PSScriptRoot/EditorStudy.ps1"
    Wait-SillageEditorStartup $proc (Join-Path $home6 'UE.log')
}
$secondsPerPair=if($exercise){115}else{55}
$deadline6=(120+$secondsPerPair*$pairs.Split('+').Count)*1000
if(!$proc.WaitForExit($deadline6)){$proc.Kill($true);$proc.WaitForExit();throw 'Prise interrompue après le délai.'}
if(!(Test-Path -LiteralPath "$proof/run.log")){
    throw "Arrêt avant la première capture (code $($proc.ExitCode)). Consulter $home6/UE.log"
}
$rows=Get-Content -LiteralPath "$proof/run.log"
$rows|Select-Object -Last 7
if($proc.ExitCode -or ($rows -match '^FAIL ') -or $rows[-1] -notmatch '^DONE .*failed=0$'){throw 'Prise incomplète.'}
if((Get-FileHash -LiteralPath $runner).Hash -ne $hash){throw 'Module modifié pendant la prise.'}
if(!$Editor){
    python -B QA/ChapterPackage.py $base --compare "$home6/Windows.json"
    if($LASTEXITCODE){throw 'Paquet modifié pendant la prise.'}
}
python -B QA/ChapterViews.py $Case --record
if($LASTEXITCODE){throw 'Vérifier les vues.'}
