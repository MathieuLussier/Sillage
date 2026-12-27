# Run from the normal menu and normal character rules, using isolated ledgers.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Root,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Case,
    [ValidateRange(1,4)][int]$Players=1,
    [ValidateRange(1,2147483647)][int]$Seed=917,
    [ValidateRange(0,3)][int]$UntilStop=0,
    [ValidateRange(0,12)][int]$ChapterStage=0,
    [ValidateRange(0,2)][int]$Explore=0,
    [switch]$ChapterAudio,[switch]$SplitRoutes,[switch]$ArchiveSteps,[switch]$RejoinAtStop,[switch]$HostLossAtStop,
    [ValidatePattern('^A01-Borne[0-9]+$')][string]$SoloStop,
    [switch]$Editor,[switch]$Quick,[switch]$KeepKit,[switch]$Resume,[switch]$InspectVault,[switch]$SimLag,[switch]$Large,[switch]$English
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($PSVersionTable.PSVersion.Major -lt 7 -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'PowerShell 7 et SILLAGE_QA_LOCAL=1 requis.'}
if($SplitRoutes -and ($Players -ne 2 -or $Editor -or $InspectVault -or $Resume)){throw 'Deux joueurs requis pour une traversée neuve sur Windows.'}
if($Quick -and (!$Editor -or $Players -ne 1)){throw 'Accélération de développement réservée au solo en éditeur.'}
if($ChapterStage -and !$Editor){throw 'Catalogue privé réservé aux essais de développement dans Unreal Editor.'}
if($Resume -and $InspectVault){throw 'Deux modes de reprise.'}
$shared=$Case -cmatch '^A01-DeuxParties[0-9]+[a-zA-Z]?Solo[a-zA-Z0-9]*$'
$firstHaltCopy=$Case -cmatch '^A01-Borne[0-9]+Suite[a-zA-Z0-9]*$'
# The packaged migration uses a fresh directory with only the verified A01
# saves. No command-line catalogue override or earlier process log is accepted.
$stagePair=($Editor -and $ChapterStage -eq 2 -and ($firstHaltCopy -or $shared)) -or
    (!$Editor -and !$ChapterStage -and $firstHaltCopy)
$upgrade=$ArchiveSteps -and $Resume -and $stagePair -and $KeepKit -and !$Quick -and
    !$UntilStop -and !$Explore -and !$InspectVault -and $Players -eq 1
if($shared -and !$upgrade){throw 'La reprise solo du carnet partagé exige un deuxième catalogue et un observateur.'}
if($SoloStop -and ($Players -ne 2 -or $Seed -ne 917 -or $UntilStop -ne 1 -or $Resume -or
        $KeepKit -or $InspectVault -or $SimLag -or $Case -cnotmatch '^A01-DeuxParties[0-9]+[a-zA-Z]?$')){
    throw 'Le témoin de coexistence exige un nouveau duo de graine 917 et la première halte payée.'
}
if($ArchiveSteps -and (($Resume -and !$upgrade) -or $InspectVault -or $Players -ne 1)){
    throw 'Observer une partie solo neuve ou la copie de halte vérifiée de JourneyBoundary.'
}
if($Explore -and ($Players -ne 1 -or !$KeepKit)){throw 'Les détours se vérifient en solo à tenue inchangée.'}
if($Players -gt 1 -and ($English -or $Large)){throw "L’affichage des groupes est déjà défini selon le siège."}
$locale6=if($English){'en'}else{'fr'}
if($SimLag -and $Players -lt 2){throw 'Le délai exige un invité.'}
if($RejoinAtStop -and (!$Resume -or !$KeepKit -or $Players -ne 2 -or $UntilStop -ne 1 -or $SimLag)){
    throw 'Cette interruption vise le duo repris à la première halte, sans nouvel achat, dans sa copie de banc.'
}
if($HostLossAtStop -and (!$Resume -or !$KeepKit -or $Players -ne 2 -or $UntilStop -or $SimLag -or
        $RejoinAtStop -or $InspectVault -or $Case -notmatch '^A01-RetourHote')){
    throw "Ce scénario exige un duo repris sur la copie de banc réservée à la fermeture de l’hôte."
}
$base=(Resolve-Path -LiteralPath $Root).Path
$prefix=''
if($Editor){
    if($base -ne $PWD.Path){throw 'La racine éditeur doit être le projet courant.'}
    $exe='F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $prefix='"'+$base+'\Sillage.uproject" -game '
    if($ChapterStage){$prefix+='-ArcPreview '}
    if($ChapterStage){$prefix+="-ChapterStage=$ChapterStage "}
}else{
    $exe=Join-Path $base 'Sillage.exe'
    python -B Astra/astra.py paquet $base
    if($LASTEXITCODE){throw 'Version non vérifiée.'}
    $expected=((Get-Content Config/DefaultGame.ini | Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=','')
    if((Get-Item -LiteralPath $exe).VersionInfo.ProductVersion -ne $expected){throw 'Révision Windows incorrecte.'}
}
$user=Join-Path $PWD "Local/Phase6/Journey/$Case"
$proof=Join-Path $user 'Saved/BancEssai'
if(!($Resume -or $InspectVault) -and (Test-Path -LiteralPath $user)){throw 'Utiliser un nouveau dossier pour une aventure neuve.'}
if(($Resume -or $InspectVault) -and !(Test-Path -LiteralPath $proof)){throw 'Première prise introuvable.'}
New-Item -ItemType Directory -Force -Path $proof | Out-Null
$group=$Players -gt 1
$returned=$false
if(($RejoinAtStop -or $HostLossAtStop) -and (!(Test-Path -LiteralPath "$user/Source.json") -or
       (Test-Path -LiteralPath "$proof/Peer1/run.log") -or (Test-Path -LiteralPath "$proof/Peer2/run.log"))){
    throw 'La reprise avec coupure exige une copie neuve produite par JourneyReturn.py.'
}
$session=Get-Date -Format 'yyyyMMdd-HHmmss'
$visit=Get-Random -Minimum 1 -Maximum 2000000000
$started=@{}
$logs=@{}
$prior=@{}
$engineFiles=@{}
$watch=[Diagnostics.Stopwatch]::StartNew()
$relay=$null
$oldBench=$env:SILLAGE_QA_BENCH
$oldLimit=$env:SILLAGE_QA_DELAY_LIMIT
# Keep copies of complete, atomically renamed solo records. Share delete
# so that observation never prevents a new write from replacing either slot.
# A gap in the observed serials is reported by the separate reader.
$receipts=Join-Path $user 'Etapes'
$observer=$null
$runner=if($Editor){Join-Path $base 'Binaries/Win64/UnrealEditor-Sillage.dll'}else{Join-Path $base 'Sillage/Binaries/Win64/Sillage-Win64-Shipping.exe'}
$runtime=(Get-FileHash -LiteralPath $runner).Hash
$published=[int]([regex]::Match((Get-Content Source/Sillage/Campaign.h -Raw),'int PublishedChapterStage=(\d+);').Groups[1].Value)
$actualStage=if($ChapterStage){$ChapterStage}else{$published}
if($actualStage -lt $published -or $published -lt 1){throw 'Catalogue non pris en charge.'}
if($upgrade -and !$Editor -and ($actualStage -ne 2 -or $expected -cne '2.0.0-alpha.27' -or
        !(Test-Path -LiteralPath "$user/StageOne.json") -or
        @(Get-ChildItem -LiteralPath $user -Filter 'Module-*.json').Count)){
    throw 'La migration entre Windows exige une copie isolée de la première halte et le second catalogue.'
}
$stamp=''
if(!$Editor){
    $stamp=python -B QA/ChapterPackage.py $base --record "$user/Windows-$session.json"
    if($LASTEXITCODE -or $stamp -cnotmatch '^[A-F0-9]{64}$'){throw 'Empreinte du Windows absente.'}
    foreach($earlier in Get-ChildItem -LiteralPath $user -Filter 'Module-*.json'){
        $oldBuild=Get-Content -Raw -LiteralPath $earlier.FullName|ConvertFrom-Json
        if($oldBuild.package -cne $stamp){throw 'Mélange de versions lors de la reprise.'}
    }
}
if($SoloStop){
    if($actualStage -ne 1){throw 'Premier catalogue requis.'}
    $extra=if($Editor){@()}else{@('--windows',$stamp)}
    python -B QA/JourneyOverlap.py $Case --host $SoloStop --module $runtime @extra
    if($LASTEXITCODE){throw 'Copie du solo non vérifiée.'}
}
$initialReport=if($Case -match '^A01-Rattrapage'){"$user/Avant.json"}else{"$user/Source.json"}
if($Case -match '^A01-Rattrapage' -and (!$Resume -or $Players -ne 2 -or !$KeepKit -or $UntilStop -ne 2 -or
        !(Test-Path -LiteralPath $initialReport))){
    throw "Le rattrapage exige la copie de JourneyCatchup et la deuxième halte sans achat."
}
if($Resume -and $Players -eq 2 -and (Test-Path -LiteralPath $initialReport)){
    $receiptSource=Get-Content -LiteralPath $initialReport -Raw|ConvertFrom-Json
    $origin=$receiptSource.fixture
    if($origin){
        if($Seed -ne 917 -or $actualStage -ne $origin.stage -or $runtime -cne $origin.module -or
           [string]$origin.package -cne [string]$stamp -or $actualStage -lt 2){
            throw "L’aventure reprise et le module actif doivent être identiques."
        }
    }elseif($Case -match '^A01-Rattrapage' -and (!$Editor -or $ChapterStage -ne 3 -or $runtime -cne $receiptSource.editor)){
        throw "La copie de rattrapage historique exige le module initial."
    }elseif($HostLossAtStop -and (!$Editor -or $ChapterStage -ne 3)){
        throw "L’ancien scénario de fermeture exige l’étude à trois actes."
    }
}
if($InspectVault){
    # Before the next game overwrites the older alternate slot, preserve
    # the two final writes per seat and the host snapshot as a single set.
    $archive=Join-Path $user 'AvantCoffre'
    $snapshots=@(Get-ChildItem -LiteralPath $proof -Recurse -File | Where-Object {$_.Name -in 'A.sav','B.sav','run.log','Company.sav'})
    foreach($id in 1..$Players){
        $folder=if($group){Join-Path $proof "Peer$id"}else{$proof}
        foreach($name in 'A.sav','B.sav','run.log'){
            if(!(Test-Path -LiteralPath (Join-Path $folder $name) -PathType Leaf)){throw "Carnet incomplet pour le siège $id"}
        }
    }
    if(!(Test-Path -LiteralPath $archive)){
        Copy-Item -LiteralPath $proof -Destination $archive -Recurse -ErrorAction Stop
    }
    foreach($origin in $snapshots){
        $dest=Join-Path $archive ([IO.Path]::GetRelativePath($proof,$origin.FullName))
        if((Get-FileHash -LiteralPath $origin.FullName).Hash -ne (Get-FileHash -LiteralPath $dest).Hash){
            throw "Conserver la prise initiale, les fichiers déjà archivés diffèrent."
        }
    }
}
$record=Join-Path $user "Module-$session.json"
if(Test-Path -LiteralPath $record){throw 'Conserver la trace de la prise.'}
[ordered]@{seed=$Seed;stage=$ChapterStage;editor=$Editor.IsPresent;hash=$runtime;visit=$visit;players=$Players;published=$actualStage;package=$stamp;
    language=$locale6;large=$Large.IsPresent;streets=$SplitRoutes.IsPresent;explore=$Explore;quick=$Quick.IsPresent;keep=$KeepKit.IsPresent;resume=$Resume.IsPresent;vault=$InspectVault.IsPresent;delay=$SimLag.IsPresent} |
    ConvertTo-Json|Set-Content -LiteralPath $record -Encoding utf8NoBOM
if($ArchiveSteps){
    $original=if($shared){'Overlap.json'}else{'StageOne.json'}
    if($upgrade -and (!(Test-Path -LiteralPath "$user/$original") -or
                      (Test-Path -LiteralPath "$proof/run.log") -or (Test-Path -LiteralPath $receipts))){
        throw 'Une copie neuve du premier dépôt est requise.'
    }
    New-Item -ItemType Directory -Path $receipts|Out-Null
    [ordered]@{seed=$Seed;stage=$ChapterStage;published=$actualStage;editor=$Editor.IsPresent;hash=$runtime;package=$stamp} |
        ConvertTo-Json|Set-Content -LiteralPath "$receipts/Build.json" -Encoding utf8NoBOM
}
function Start-JourneyObserver {
    $worker=Start-Process python -ArgumentList "-B QA/JourneyObserver.py $Case" -WindowStyle Hidden -PassThru -WorkingDirectory $PWD.Path -RedirectStandardOutput "$receipts/Observer.txt" -RedirectStandardError "$receipts/Observer.err"
    $worker
}
function Stop-JourneyObserver {
    if(!$observer.HasExited){
        [IO.File]::WriteAllText((Join-Path $proof 'JourneyObservation.stop'),'1')
        if(!$observer.WaitForExit(10000)){
            $observer.Kill()
            $observer.WaitForExit()
            throw 'Arrêt forcé du lecteur des sauvegardes.'
        }
    }
    if($observer.ExitCode){
        Get-Content "$receipts/Observer.err"
        throw 'Lecture des sauvegardes incomplète.'
    }
    Get-Content "$receipts/Observer.txt"
}
function Get-JourneyRows([int]$Seat){
    # The app opens run.log for every append. An external reader can make
    # the next open fail on Windows. In Editor read its separate UE_LOG
    # output instead. Shipping can have engine logging compiled out.
    if($Editor){
        $stream=$engineFiles[$Seat]
        if(![IO.File]::Exists($stream)){return}
        try{
            $handle=[IO.FileStream]::new($stream,[IO.FileMode]::Open,[IO.FileAccess]::Read,
                ([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
        }catch [IO.IOException]{if($started[$Seat].HasExited){throw};return}
        try{
            $reader=[IO.StreamReader]::new($handle,[Text.Encoding]::UTF8,$true)
            try{$body=$reader.ReadToEnd()}finally{$reader.Dispose()}
        }finally{$handle.Dispose()}
        foreach($hit in [regex]::Matches($body,'(?m)LogTemp: Display: SKY ([^\r\n]*)\r?\n')){
            $hit.Groups[1].Value
        }
        return
    }
    if(Test-Path -LiteralPath $logs[$Seat]){Get-Content -LiteralPath $logs[$Seat] | Select-Object -Skip $prior[$Seat]}
}
function Start-JourneyClient([int]$Seat){
    $folder=if($group){Join-Path $proof "Peer$Seat"}else{$proof}
    $logs[$Seat]=Join-Path $folder 'run.log'
    $prior[$Seat]=if(Test-Path -LiteralPath $logs[$Seat]){@(Get-Content -LiteralPath $logs[$Seat]).Count}else{0}
    $options=if($group){" -CoopTest=$Seat -PartySize=$Players"}else{''}
    if($Explore){$options+=" -JourneyExplore=$Explore"}
    if($ChapterAudio){$options+=' -ChapterAudio'}
    if($Quick){$options+=' -JourneyFast'}
    if($SplitRoutes){$options+=' -SplitRoutes'}
    if($KeepKit){$options+=' -KeepKit'}
    if($Large){$options+=' -JourneyLarge'}
    if($Resume){$options+=' -ContinueJourney'}
    if($InspectVault){$options+=' -InspectVault'}
    if($SimLag -and $Seat -eq 2){$options+=' -SimLag'}
    $size=if($group){' -ResX=1024 -ResY=576 -corelimit=3'}else{' -ResX=1600 -ResY=900 -corelimit=5'}
    $line=$prefix+"-SkyTest -Journey -JourneySeed=$Seed -JourneyVisit=$visit -UntilStop=$UntilStop -SkyLang=$locale6 -windowed -ForceRes -RenderOffscreen -nosound -nosplash -unattended -nop4"+$size+' -UserDir="'+$user+'" -abslog="'+$user+"\UE-$session-$Seat.log"+'"'+$options
    $leaf=if($returned -and $Seat -eq 2){"UE-$session-2-retour.log"}else{"UE-$session-$Seat.log"}
    $line=$line.Replace("UE-$session-$Seat.log",$leaf)
    $engineFiles[$Seat]=Join-Path $user $leaf
    if([IO.File]::Exists($engineFiles[$Seat])){throw 'Préserver la trace de la session précédente.'}
    if($RejoinAtStop -or $HostLossAtStop){$line+=' -FORCELOGFLUSH'}
    $started[$Seat]=Start-Process -FilePath $exe -ArgumentList $line -WorkingDirectory $base -PassThru -WindowStyle Hidden
    Write-Output "Joueur $Seat PID $($started[$Seat].Id) · $($logs[$Seat])"
}
try{
    if($ArchiveSteps){
        # Time the observer itself. The module manifest can take longer
        # than this entire deadline on a cold disk, before Python starts.
        $observerStart=[Diagnostics.Stopwatch]::StartNew()
        $observer=Start-JourneyObserver
        while(![IO.File]::Exists("$receipts/Observer.ready")){
            if($observer.HasExited -or $observerStart.Elapsed.TotalSeconds -gt 15){throw 'Lecteur des sauvegardes indisponible.'}
            Start-Sleep -Milliseconds 50
        }
    }
    # The invitation is written before LISTEN. Do not compete with
    # run.log appends while a shipping process is running.
    $invitation=Join-Path $proof 'Room.txt'
    $previousInvitation=if([IO.File]::Exists($invitation)){[IO.File]::GetLastWriteTimeUtc($invitation).Ticks}else{0}
    Start-JourneyClient 1
    if($group -and !$InspectVault){
        $startup=0
        if($Editor){
            . "$PSScriptRoot/EditorStudy.ps1"
            Wait-SillageEditorStartup $started[1] $engineFiles[1]
            $startup=$watch.Elapsed.TotalSeconds
        }
        while(![IO.File]::Exists($invitation) -or [IO.File]::GetLastWriteTimeUtc($invitation).Ticks -le $previousInvitation -or
              [IO.FileInfo]::new($invitation).Length -eq 0){
            if($watch.Elapsed.TotalSeconds-$startup -gt 120 -or $started[1].HasExited){throw "L’hôte n’a pas ouvert son salon."}
            Start-Sleep -Milliseconds 400
        }
        if($SimLag){
            $env:SILLAGE_QA_BENCH=$proof
            $env:SILLAGE_QA_DELAY_LIMIT='6600'
            $relay=Start-Process python -ArgumentList '-B QA/Delay.py' -WindowStyle Hidden -PassThru -RedirectStandardOutput "$user/Delay-$session.log" -RedirectStandardError "$user/Delay-$session.err"
            $since=$watch.Elapsed.TotalSeconds
            while(!(Test-Path -LiteralPath "$proof/DelayRoom.txt") -or $watch.Elapsed.TotalSeconds-$since -lt .6){
                if($relay.HasExited -or $watch.Elapsed.TotalSeconds-$since -gt 12){throw 'Relais indisponible.'}
                Start-Sleep -Milliseconds 200
            }
        }
    }
    for($id=2;$id -le $Players;$id++){
        Start-JourneyClient $id
        Start-Sleep -Milliseconds 450
    }
    if($HostLossAtStop){
        # Only these two processes, in a new copy of the paid halt. The
        # guest must notice the loss autonomously before its next start.
        $hostStart=$watch.Elapsed.TotalSeconds
        while($true){
            $one=@(Get-JourneyRows 1)
            $two=@(Get-JourneyRows 2)
            if($started[1].HasExited -or $started[2].HasExited -or $watch.Elapsed.TotalSeconds-$hostStart -gt 135 -or
               (($one+$two) -match '^(FAIL |REST |ENTRY act=2 )')){throw 'Halte commune non atteinte.'}
            if(($one -match '^STOP act=1 ') -and ($two -match '^STOP act=1 ')){break}
            Start-Sleep -Milliseconds 90
        }
        [DateTime]::UtcNow.ToString('O')|Set-Content -LiteralPath "$user/CoupureHote.txt"
        $started[1].Kill($true)
        $started[1].WaitForExit()
        if(!$started[2].WaitForExit(55000)){throw "L’invité ne quitte pas la partie après la fermeture de l’hôte."}
        [DateTime]::UtcNow.ToString('O')|Add-Content -LiteralPath "$user/CoupureHote.txt"
        Copy-Item -LiteralPath $proof -Destination "$user/ApresCoupure" -Recurse
        python -B QA/JourneyReturn.py $Case absent
        if($LASTEXITCODE){throw 'Vérifier les traces sur la copie interrompue.'}
        return
    }
    $done=@{}
    $next=0
    while($done.Count -lt $Players){
        for($id=1;$id -le $Players;$id++){
            if($done.ContainsKey($id)){continue}
            $proc=$started[$id]
            $rows=if($Editor -or $RejoinAtStop){@(Get-JourneyRows $id)}else{@()}
            if($RejoinAtStop -and !$returned -and $id -eq 2 -and ($rows -match '^STOP act=1 ')){
                if($proc.HasExited -or ($rows -match '^FAIL ')){throw 'Invité sorti avant le point de coupure.'}
                # Terminate only the guest we launched. The player profile and all
                # original evidence remain outside this disposable copy.
                $proc.Kill($true)
                $proc.WaitForExit()
                $returned=$true
                $then=[DateTime]::UtcNow
                $then.ToString('O')|Set-Content -LiteralPath "$user/Coupure.txt"
                $trace=Join-Path $proof 'Peer1/Company.sav'
                # The game drops a silent member after 4 s and checkpoints at
                # least every 5 s. Require a subsequent checkpoint, not a timer.
                while([IO.File]::GetLastWriteTimeUtc($trace) -lt $then.AddSeconds(5)){
                    if($started[1].HasExited -or ([DateTime]::UtcNow-$then).TotalSeconds -gt 21){
                        throw "Aucune sauvegarde par l’hôte resté seul."
                    }
                    Start-Sleep -Milliseconds 250
                }
                Copy-Item -LiteralPath $trace -Destination "$user/Seul.sav"
                python -B QA/JourneyReturn.py $Case alone
                if($LASTEXITCODE){throw "L’absence de l’invité n’est pas établie."}
                [DateTime]::UtcNow.ToString('O')|Add-Content -LiteralPath "$user/Coupure.txt"
                Start-JourneyClient 2
                continue
            }
            if($proc.HasExited){
                $rows=@(Get-JourneyRows $id)
                $rows|Select-Object -Last 19
                if(!($rows -match '^DONE .*failed=0') -or !($rows -match '^TRAVEL completed=1') -or ($rows -match '^FAIL ') -or $proc.ExitCode){throw "Échec joueur $id"}
                if(!$Editor){
                    $checkingRecord=$false
                    $records=0
                    foreach($eventRow in $rows){
                        if($eventRow -match '^PASS Completed act recorded with the receipt'){
                            if($checkingRecord){throw "Double contrôle du record pour le joueur $id."}
                            $checkingRecord=$true
                        }elseif($eventRow -match '^PASS Every receipt and copy'){
                            if(!$checkingRecord){throw "Dépôt sans contrôle du record pour le joueur $id."}
                            $checkingRecord=$false
                            $records++
                        }
                    }
                    if($checkingRecord -or (!$InspectVault -and !$records)){
                        throw "Record et reçu non vérifiés ensemble pour le joueur $id."
                    }
                }
                if(!$Editor){
                    # Shipping may not have an Unreal log. Preserve each
                    # complete session after the process has closed its file.
                    $file6=Join-Path $user "Trace-$session-$id.log"
                    if(Test-Path -LiteralPath $file6){throw 'Conserver cette prise Windows.'}
                    $rows|Set-Content -LiteralPath $file6 -Encoding utf8NoBOM
                    $digest6=(Get-FileHash -LiteralPath $file6).Hash
                    [ordered]@{peer=$id;visit=$visit;exit=$proc.ExitCode;count=$rows.Count;hash=$digest6;package=$stamp} |
                        ConvertTo-Json|Set-Content -LiteralPath "$file6.json" -Encoding utf8NoBOM
                }
                $done[$id]=$true
            }elseif($watch.Elapsed.TotalSeconds -ge $next){
                Write-Output "$id · $($rows|Select-Object -Last 1)"
            }
        }
        if($watch.Elapsed.TotalSeconds -ge $next){$next=$watch.Elapsed.TotalSeconds+30}
        if($relay -and $relay.HasExited -and !(Get-Content "$user/Delay-$session.log" | Select-String -Pattern '^UDP packets=[1-9]')){
            throw 'Le relais est sorti avant le premier contact.'
        }
        if($watch.Elapsed.TotalSeconds -gt 6800){throw 'Parcours interrompu après le délai de sécurité.'}
        if($observer -and $observer.HasExited){throw 'Le lecteur des écritures est sorti en cours de partie.'}
        if($done.Count -lt $Players){Start-Sleep -Seconds 1}
    }
    if($RejoinAtStop){
        if(!$returned){throw 'Aucune interruption détectée.'}
        python -B QA/JourneyReturn.py $Case check
        if($LASTEXITCODE){throw "Le retour n’est pas conforme."}
    }
    if(!$InspectVault -and $Players -gt 1){
        $reference=@(Get-JourneyRows 1|Where-Object {$_ -match '^ENTRY '}|ForEach-Object {$_ -replace ' peer=\d+ seat=\d+','' -replace ' t=.*$',''})
        if(!$reference.Count){throw 'Aucune entrée enregistrée.'}
        for($id=2;$id -le $Players;$id++){
            $seen=@(Get-JourneyRows $id|Where-Object {$_ -match '^ENTRY '}|ForEach-Object {$_ -replace ' peer=\d+ seat=\d+','' -replace ' t=.*$',''})
            if(($reference -join '|') -cne ($seen -join '|')){throw "Trajets différents pour le joueur $id"}
        }
    }
    if(!$Editor){
        python -B QA/ChapterPackage.py $base --compare "$user/Windows-$session.json"
        if($LASTEXITCODE){throw 'Windows modifié entre le début et la fin du parcours.'}
    }
    Write-Output "Preuves $proof"
}finally{
    foreach($proc in $started.Values){
        if(!$proc.HasExited -and !$proc.WaitForExit(2000)){$proc.Kill($true);$proc.WaitForExit()}
    }
    if($relay -and !$relay.HasExited -and !$relay.WaitForExit(15000)){$relay.Kill();$relay.WaitForExit()}
    $env:SILLAGE_QA_BENCH=$oldBench
    $env:SILLAGE_QA_DELAY_LIMIT=$oldLimit
    if($observer){Stop-JourneyObserver}
}
