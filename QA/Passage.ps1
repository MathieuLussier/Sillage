# Frontière injectée, seuls les choix, le contrôle et le disque sont réels.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Root,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Case,
    [ValidateSet('fr','en')][string]$Lang='fr',
    [ValidateSet('Death','Abandon')][string]$Loss,
    [switch]$Editor,[switch]$Large,[switch]$Resume
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($PSVersionTable.PSVersion.Major -lt 7 -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'PowerShell 7 et profil QA local requis.'}
$base=(Resolve-Path -LiteralPath $Root).Path
$prefix=''
$stage=[int]([regex]::Match((Get-Content Source/Sillage/Campaign.h -Raw),'int PublishedChapterStage=(\d+);').Groups[1].Value)
if($stage -lt 1 -or $stage -gt 12){throw 'Catalogue de campagne indéterminé.'}
$expected=((Get-Content Config/DefaultGame.ini | Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=','')
if($Editor){
    . "$PSScriptRoot/EditorStudy.ps1"
    if($base -ne $PWD.Path){throw 'La racine éditeur doit être le projet courant.'}
    $exe='F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $prefix='"'+$base+'\Sillage.uproject" -game -ArcPreview '
    if($Loss -and $stage -lt 3){$stage=3;$prefix+='-ChapterStage=3 '}
}else{
    if($Loss -and $stage -lt 3){throw 'Cette vérification exige un Windows dans lequel le III est ouvert.'}
    $exe=Join-Path $base 'Sillage.exe'
    python -B Astra/astra.py paquet $base
    if($LASTEXITCODE){throw 'Version non vérifiée.'}
    if((Get-Item -LiteralPath $exe).VersionInfo.ProductVersion -ne $expected){throw 'Révision Windows incorrecte.'}
}
$user=Join-Path $PWD "Local/Phase6/Passage/$Case"
$proof=Join-Path $user 'Saved/BancEssai/CampaignTour'
$log=Join-Path $proof 'run.log'
if(!$Resume -and (Test-Path -LiteralPath $user)){throw 'Utiliser un nouvel identifiant de preuve.'}
if($Resume -and !(Test-Path -LiteralPath $log)){throw 'Aucune première prise.'}
New-Item -ItemType Directory -Force -Path $user | Out-Null
$prior=if($Resume){@(Get-Content -LiteralPath $log).Count}else{0}
$options=if($Large){' -JournalLarge'}else{''}
if($Resume){$options+=' -CampaignResume'}
if($Loss){
    if($Resume -and ((Get-Content -LiteralPath "$user/Mode.txt" -Raw).Trim() -cne $Loss)){throw 'Mode de reprise incompatible.'}
    if(!$Resume){$Loss|Set-Content -LiteralPath "$user/Mode.txt" -Encoding utf8NoBOM}
    $options+=' -Campaign'+$Loss
}elseif(Test-Path -LiteralPath "$user/Mode.txt"){throw 'Préciser le même type de perte à la relance.'}
$line=$prefix+'-SkyTest -CampaignTour -SkyLang='+$Lang+' -windowed -ForceRes -ResX=1600 -ResY=900 -RenderOffscreen -nosound -nosplash -unattended -nop4 -corelimit=4 -UserDir="'+$user+'" -abslog="'+$user+'\UE'+[int]$Resume.IsPresent+'.log"'+$options
$runner=if($Editor){Join-Path $base 'Binaries/Win64/UnrealEditor-Sillage.dll'}else{Join-Path $base 'Sillage/Binaries/Win64/Sillage-Win64-Shipping.exe'}
$index=[int]$Resume.IsPresent
$record=Join-Path $user "Module$index.json"
$trace=Join-Path $user "Trace$index.log"
$win=Join-Path $user "Windows$index.json"
foreach($path in @($record,$trace,"$trace.json",$win,"$user/UE$index.log")){
    if(Test-Path -LiteralPath $path){throw 'Conserver la trace de la prise.'}
}
$digest=(Get-FileHash -LiteralPath $runner).Hash
$stamp=''
if(!$Editor){
    if($Resume){
        $match=python -B QA/ChapterPackage.py $base --compare "$user/Windows0.json"
        if($LASTEXITCODE -or $match -cnotmatch '^[A-F0-9]{64}$'){throw 'Autre paquet à la reprise.'}
    }
    $stamp=python -B QA/ChapterPackage.py $base --record $win
    if($LASTEXITCODE -or $stamp -cnotmatch '^[A-F0-9]{64}$'){throw 'Empreinte Windows absente.'}
}
$meta=[ordered]@{format=2;editor=$Editor.IsPresent;hash=$digest;lang=$Lang;large=$Large.IsPresent;
    loss=$Loss;resume=$Resume.IsPresent;version=$expected;stage=$stage;package=$stamp}
$incoming=[ordered]@{}
if($Resume){
    $before=Get-Content -LiteralPath "$user/Module0.json" -Raw | ConvertFrom-Json -AsHashtable
    if($before.resume -ne $false -or $before.Count -ne $meta.Count){throw 'Première prise incompatible.'}
    foreach($key in $meta.Keys){
        if($key -ne 'resume' -and (!$before.Contains($key) -or $before[$key] -cne $meta[$key])){
            throw "Reprise sur une autre configuration ($key)."
        }
    }
    $previous=Get-Content -LiteralPath "$user/Trace0.log.json" -Raw|ConvertFrom-Json
    if((Get-FileHash -LiteralPath "$user/Trace0.log").Hash -cne $previous.hash -or
       (Compare-Object (Get-Content "$user/Trace0.log") (Get-Content -LiteralPath $log) -SyncWindow 0)){
        throw 'Journal de la première prise modifié.'
    }
    foreach($file in 'A.sav','B.sav'){
        $incoming[$file]=(Get-FileHash -LiteralPath "$proof/$file").Hash
        if($incoming[$file] -cne $previous.saves.$file){throw "Carnet différent avant reprise ($file)."}
    }
}
$meta|ConvertTo-Json|Set-Content -LiteralPath $record -Encoding utf8NoBOM
$process=Start-Process -FilePath $exe -ArgumentList $line -WorkingDirectory $base -PassThru -WindowStyle Hidden
if($Editor){Wait-SillageEditorStartup $process "$user/UE$index.log"}
if(!$process.WaitForExit(210000)){
    if(!$process.HasExited){$process.Kill($true);$process.WaitForExit()}
    throw "Délai du banc dépassé, processus $($process.Id) arrêté."
}
$rows=@(Get-Content -LiteralPath $log | Select-Object -Skip $prior)
$rows
if($process.ExitCode -or $rows[0] -notmatch '^OPEN ' -or $rows[-1] -notmatch '^DONE .*failed=0$' -or
   @($rows -match '^DONE ').Count -ne 1 -or ($rows -match '^FAIL ')){throw 'Échec du passage injecté.'}
$frames=if($Resume){@('return')}else{@('stop','gear','powers','origin','forecast','quote','talents','reserve')}
if($Loss){
    $frames=if($Resume){@('closed')}elseif($Loss -eq 'Death'){@('lost')}else{@('confirm','lost')}
    if($Resume){
        if(($rows -match '^END ') -or !($rows -match '^PASS Reopen after loss')){throw 'Partie comptée à nouveau ou dépôt manquant.'}
    }elseif(@($rows|Where-Object {$_ -match '^END '}).Count -ne 1 -or !($rows -match '^PASS Loss in III')){
        throw 'La partie doit se terminer une seule fois en III.'
    }elseif(@($rows -match '^PASS Result compares against the profile immediately before finish').Count -ne 1){
        throw 'Le bilan doit contrôler les classes et succès déjà acquis.'
    }
}
$images=[ordered]@{}
foreach($shot in $frames){
    if((Get-Item -LiteralPath (Join-Path $proof "$shot.png")).Length -lt 16384){throw "Capture absente $shot"}
    $images[$shot]=(Get-FileHash -LiteralPath "$proof/$shot.png").Hash
}
if((Get-FileHash -LiteralPath $runner).Hash -cne $digest){throw 'Module différent après exécution.'}
if(!$Editor){
    $recheck=python -B QA/ChapterPackage.py $base --compare $win
    if($LASTEXITCODE -or $recheck -cne $stamp){throw 'Le paquet a changé en cours de test.'}
}
# Shipping may lack a UE log. Keep both process transcripts independently
# and compare them with the cumulative short log when reading the proof.
$rows|Set-Content -LiteralPath $trace -Encoding utf8NoBOM
$outgoing=[ordered]@{}
foreach($file in 'A.sav','B.sav'){$outgoing[$file]=(Get-FileHash -LiteralPath "$proof/$file").Hash}
[ordered]@{resume=$Resume.IsPresent;exit=$process.ExitCode;count=$rows.Count;hash=(Get-FileHash -LiteralPath $trace).Hash;
    module=$digest;package=$stamp;incoming=$incoming;saves=$outgoing;images=$images} |
    ConvertTo-Json -Depth 4|Set-Content -LiteralPath "$trace.json" -Encoding utf8NoBOM
Write-Output "Preuves $proof"
