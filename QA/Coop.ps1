param([string]$Root='Livraison\ActI-Alpha25\Windows',[ValidateSet('2','3','4','FenTrial','Guardian','Epic','Migration','Profile7','Profile8','Profile9','Profile10','Profile11','UI','Directory','Pair','Browser','Graphics','Reload','Upgrade','Fates','Effects','Depths','Showcase','Story','Restore','Guide','Lobby')][string]$Mode='2',[switch]$Render,[switch]$SimLag,[switch]$LobbyHeroes,[switch]$WithoutShield,[switch]$GuideUHD,[switch]$LegacyCheckpoint,[switch]$StampedCheckpoint,[string]$GuestRoot,[switch]$MotionTrace,
      [guid]$CheckpointStudy=[guid]::Empty,[switch]$Editor,[switch]$FenRescue,[ValidateRange(-1,3)][int]$Crossing=0,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$CampaignCase)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
# Optional checkout-local test root. Never share Room.txt between simultaneous QA builds.
$testRoot="$env:LOCALAPPDATA\Sillage"
$testDirFlag=''
if($FenRescue -and (!$CampaignCase -or $Mode -ne 'FenTrial' -or !$Render -or $GuestRoot)){
    throw 'La chute contrôlée nécessite deux profils FenTrial isolés avec rendu.'
}
$localMotion=$CampaignCase -and $Mode -in '2','3','4','Effects' -and $Render -and $MotionTrace -and !$GuestRoot
if($CampaignCase -and ($env:SILLAGE_QA_LOCAL -ne '1' -or $CheckpointStudy -ne [guid]::Empty -or
        ($Mode -notin 'FenTrial','Lobby' -and !$localMotion) -or $SimLag)){throw 'Essai de salon, marais ou gestes en profils isolés uniquement.'}
if($CheckpointStudy -ne [guid]::Empty -and ($Mode -notin 'Story','Restore' -or $env:SILLAGE_QA_LOCAL -ne '1')){
    throw 'CheckpointStudy nécessite Story ou Restore et SILLAGE_QA_LOCAL=1'
}
if($env:SILLAGE_QA_LOCAL -eq '1'){
    $testRoot=Join-Path $PWD 'Local/QAProfile'
    if($CampaignCase){
        $testRoot=Join-Path $PWD "Local/Phase6/Coop/$CampaignCase"
        if(Test-Path -LiteralPath $testRoot){throw 'Conserver chaque prise de test séparément.'}
        New-Item -ItemType Directory -Path $testRoot | Out-Null
    }
    if($CheckpointStudy -ne [guid]::Empty){
        $testRoot=Join-Path $testRoot $CheckpointStudy.ToString('N')
        if($Mode -eq 'Story' -and (Test-Path -LiteralPath $testRoot)){throw 'Dossier de reprise occupé'}
        if($Mode -eq 'Restore' -and !(Test-Path -LiteralPath "$testRoot/Saved/BancEssai/Peer1/Company.sav")){throw 'Reprise absente'}
    }
    $testDirFlag=' -UserDir="'+$testRoot+'"'
}
$env:SILLAGE_QA_BENCH=Join-Path $testRoot 'Saved/BancEssai'
$homeDir=(Resolve-Path -LiteralPath $Root).Path
$bench="$testRoot\Saved\BancEssai"
if($Editor){
    if(($Mode -notin 'FenTrial','Lobby' -and !$localMotion) -or $env:SILLAGE_QA_LOCAL -ne '1' -or $GuestRoot){throw 'Editor requiert FenTrial, Lobby ou une prise de gestes en profils isolés.'}
}
if($CampaignCase -and $Editor){
    . "$PSScriptRoot/EditorStudy.ps1"
    # This study loads an editor module, not the launcher of a published package.
    # Keep its own provenance and do not promote it to Windows evidence.
    if($homeDir -ne $PWD.Path -or !(Test-Path -LiteralPath "$homeDir\Sillage.uproject")){throw "Racine de l’éditeur incorrecte."}
    $manifest=Get-Content -LiteralPath "$homeDir\Binaries\Win64\UnrealEditor.modules" -Raw|ConvertFrom-Json
    if(!$manifest.BuildId -or $manifest.Modules.Sillage -ne 'UnrealEditor-Sillage.dll'){throw 'Module de jeu introuvable.'}
    $image=Get-FileHash -LiteralPath "$homeDir\Binaries\Win64\UnrealEditor-Sillage.dll"
    [ordered]@{editor=$true; mode=$Mode; module=$manifest.Modules.Sillage; engine=$manifest.BuildId; sha256=$image.Hash} |
        ConvertTo-Json | Set-Content -LiteralPath "$testRoot\Build.json" -Encoding utf8NoBOM
    Write-Output "Unreal Editor $($manifest.BuildId) · $($image.Hash)"
}elseif($CampaignCase -or $Editor){
    if($CampaignCase){
        python -B Astra/astra.py paquet $homeDir
        if($LASTEXITCODE){throw 'Version non vérifiée.'}
    }
    $expected=(Get-Content Config/DefaultGame.ini | Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=',''
    if(!$expected -or (Get-Item -LiteralPath "$homeDir\Sillage.exe").VersionInfo.ProductVersion -ne $expected){throw 'Version du lanceur'}
}
$guestDir=if($GuestRoot){(Resolve-Path -LiteralPath $GuestRoot).Path}else{$homeDir}
$size=if($Mode -in '3','4'){[int]$Mode}else{2}
$processes=@{}
$before=@{}
$pair=[guid]::NewGuid().ToString('N')
$resolution=if($Mode -in 'Pair','Showcase','Guide','UI','Lobby','Fates','Effects'){'-ResX=1280 -ResY=720'}else{'-ResX=768 -ResY=432'}
if($WithoutShield -and $Mode -ne 'Effects'){throw 'WithoutShield nécessite -Mode Effects'}
if($LobbyHeroes -and $Mode -ne 'Lobby'){throw 'LobbyHeroes nécessite -Mode Lobby'}
if($StampedCheckpoint){
    if($LegacyCheckpoint -or !$Render -or $CheckpointStudy -eq [guid]::Empty){throw 'StampedCheckpoint demande une paire Story / Restore isolée avec rendu'}
    $resolution='-ResX=1280 -ResY=720'
}
if($GuideUHD){
    if($Mode -ne 'Guide'){throw 'GuideUHD nécessite -Mode Guide'}
    $resolution='-ResX=3840 -ResY=2160'
}
if($LegacyCheckpoint -and $Mode -notin 'Story','Restore'){throw 'LegacyCheckpoint requires Story or Restore'}
if($MotionTrace){
    if($Mode -notin '2','3','4','Effects'){throw 'MotionTrace requires 2, 3, 4 or Effects'}
    $link=if($SimLag){'Lag'}else{'Direct'}
    $video=if($Render -or $Mode -eq 'Effects'){'Render'}else{'Headless'}
    $motionFolder=(New-Item -ItemType Directory -Force -Path "Local/A191/Coop/$(Get-Date -Format yyyyMMdd-HHmmss-fff)-$Mode-$link-$video").FullName
    "Motion archive $motionFolder"
}
$start=[DateTime]::UtcNow
function Start-PartyPeer([int]$Id){
    $path="$bench\Peer$Id\run.log"
    $before[$Id]=if(Test-Path -LiteralPath $path){@(Get-Content -LiteralPath $path).Count}else{0}
    $flags="-SkyTest -CoopTest=$Id -PartySize=$size -windowed -ForceRes $resolution -nosound -nosplash -unattended -corelimit=2"
    if($Id -eq 1 -and $Render -and $MotionTrace){
        $flags=$flags.Replace($resolution,'-ResX=1280 -ResY=720')
    }
    if($Crossing){
        if($Mode -notin '2','3','4'){throw 'Crossing expects a party size'}
        $flags+=" -ExpectCrossing=$Crossing"
        if($Id -eq 1){$flags+=" -Crossing=$Crossing"}
    }
    if($Mode -eq 'FenTrial'){$flags+=' -FenTrial'}
    if($FenRescue){$flags+=' -FenRescue'}
    if($Mode -eq 'Guardian'){$flags+=' -MarchGuardian'}
    if($Mode -eq 'Fates'){$flags+=' -FateTrial'}
    if($Mode -eq 'Effects'){$flags+=' -EffectsTrial';if($WithoutShield){$flags+=' -WithoutShield'}}
    if($Mode -eq 'Depths'){$flags+=' -StoryRun -VaultTrial'}
    if($Mode -eq 'Lobby'){$flags+=' -LobbyPrep';if($LobbyHeroes){$flags+=' -LobbyHeroes'}}
    if($Mode -in 'Story','Restore'){$flags+=' -StoryRun'}
    if($Mode -eq 'Restore'){$flags+=' -RestoreRun'}
    if($StampedCheckpoint){$flags+=' -StampedCheckpoint'}
    if($LegacyCheckpoint -and $Mode -eq 'Restore'){$flags+=' -LegacyCheckpoint'}
    if($MotionTrace -and $Id -le $size){
        $flags+=' -MotionTrace'
        if($Render -or $Mode -eq 'Effects'){$flags+=' -PartyPreview -RenderOffscreen'}else{$flags+=' -nullrhi'}
    }elseif(!$StampedCheckpoint -and $Mode -notin 'Guardian','Pair','Showcase','Guide','UI','Lobby','Fates','Effects','Depths','Browser','Graphics','Reload' -and (!$Render -or ($Id -gt 1 -and !$SimLag -and $Mode -ne 'FenTrial'))){$flags+=' -nullrhi'}else{$flags+=' -PartyPreview -RenderOffscreen'}
    if($Mode -in 'Epic','Directory'){$flags+=' -EpicProbe'}
    if($Mode -in '2','3','4'){$flags+=' -MarchPeers'}
    if($Mode -eq 'Pair'){$flags+=" -DirectoryPair=$pair"}
    if($Mode -eq 'Directory'){$flags+=' -DirectoryProbe'}
    if($Mode -eq 'Reload'){$flags+=' -CheckQuality'}
    if($SimLag -and $Id -eq 2){$flags+=' -SimLag'}
    $folder=if($Id -eq 1){$homeDir}else{$guestDir}
    $exe="$folder\Sillage.exe"
    if($Editor){
        $exe='F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
        $folder=$PWD.Path
        $flags='"'+$folder+'\Sillage.uproject" -game -ArcPreview '+$flags
    }
    if($CampaignCase){$flags+=' -abslog="'+$testRoot+"\UE-$Id.log"+'"'}
    $processes[$Id]=Start-Process -FilePath $exe -WorkingDirectory $folder -ArgumentList ($flags+$testDirFlag) -WindowStyle Hidden -PassThru
}
function Read-PartyLog([int]$Id){
    $path="$bench\Peer$Id\run.log"
    if(Test-Path -LiteralPath $path){Get-Content -LiteralPath $path|Select-Object -Skip $before[$Id]}
}
function Wait-Party([string]$Message){
    # A cold Windows launch can take over 30 s before the QA host starts.
    # This does not change any connection or combat timeout in the game.
    $polls=if($Message -eq '^LISTEN'){360}else{120}
    for($j=0;$j -lt $polls;$j++){
        if($Message -eq '^LISTEN'){
            # Observe the actual invitation. Reading run.log continually can contend
            # with the one-shot UE append that announces a new QA host.
            $room=Get-Item -LiteralPath "$bench\Room.txt" -ErrorAction SilentlyContinue
            if($room -and $room.LastWriteTimeUtc -ge $start -and $room.Length -gt 0){
                Start-Sleep -Milliseconds 100
                return
            }
        }elseif($Message -eq '^BATTLE' -and $Mode -eq '4'){
            # A fresh host checkpoint is written once the run is active.
            # Poll file metadata instead of holding the UE append log open.
            $stamp=Get-Item -LiteralPath "$bench\Peer1\Company.sav" -ErrorAction SilentlyContinue
            if($stamp -and $stamp.LastWriteTimeUtc -ge $start -and $stamp.Length -gt 0){return}
        }elseif((Read-PartyLog 1) -match $Message){return}
        if($processes[1].HasExited){break}
        Start-Sleep -Milliseconds 250
    }
    Read-PartyLog 1
    # Keep a failed scenario from running alongside the next isolated fixture.
    if(!$processes[1].HasExited){[void]$processes[1].WaitForExit(125000)}
    throw "Hôte en attente de $Message"
}
if($Mode -eq 'Guide'){Start-PartyPeer 94}
elseif($Mode -eq 'Pair'){Start-PartyPeer 92;Start-Sleep -Milliseconds 800;Start-PartyPeer 91}
elseif($Mode -eq 'Showcase'){Start-PartyPeer 95}
elseif($Mode -eq 'Browser'){Start-PartyPeer 96}
elseif($Mode -in 'Graphics','Reload'){Start-PartyPeer 97}
elseif($Mode -eq 'UI'){
    Start-PartyPeer 98
 }elseif($Mode -in 'Profile7','Profile8','Profile9','Profile10','Profile11'){
    [void](New-Item -ItemType Directory -Path "$bench\Peer99" -Force)
    foreach($slot in 'A','B'){
        $v8=$Mode -eq 'Profile8';$v9=$Mode -eq 'Profile9'
        $src=if($Mode -eq 'Profile11'){'Local\Pre111-QA'}elseif($Mode -eq 'Profile10'){'Local\Pre192-QA'}elseif($v9){'Local\Pre190-QA'}elseif($v8){'Local\Pre180-QA'}else{'Local\Pre170-QA'}
        $old=Get-Item -LiteralPath "$src\$slot.sav"
        if($old.Length -ne $(if($Mode -eq 'Profile11'){114504}elseif($v9 -or $Mode -eq 'Profile10'){114424}elseif($v8){114232}else{114064})){throw 'Expected an isolated legacy save'}
        Copy-Item -LiteralPath $old.FullName -Destination "$bench\Peer99"
    }
    Start-PartyPeer 99
 }elseif($Mode -in 'Migration','Upgrade'){
    $path=if($Mode -eq 'Migration'){'Local\backup.path'}else{'Local\backup160.path'}
    $backup=Get-Content -LiteralPath $path -First 1
    [void](New-Item -ItemType Directory -Path "$bench\Peer99" -Force)
    foreach($slot in 'A','B'){Copy-Item -LiteralPath "$backup\Carnet\$slot.sav" -Destination "$bench\Peer99"}
    Start-PartyPeer 99
}else{
    Start-PartyPeer 1
    if($Mode -notin 'Epic','Directory'){
        if($Editor){Wait-SillageEditorStartup $processes[1] (Join-Path $testRoot 'UE-1.log')}
        Wait-Party '^LISTEN'
        if(!$LegacyCheckpoint -or $Mode -ne 'Story'){
            & python QA/Protocol.py
            if($LASTEXITCODE){throw 'Échec des contrôles de compatibilité'}
        }
        if($SimLag){
            $delay=Start-Process python -ArgumentList 'QA/Delay.py' -WindowStyle Hidden -PassThru -RedirectStandardOutput Local/Delay.log -RedirectStandardError Local/Delay.err
            Start-Sleep -Milliseconds 600
            if($delay.HasExited){throw 'Délai réseau indisponible'}
        }
        foreach($peer in 2..$size){Start-PartyPeer $peer; Start-Sleep -Milliseconds 600}
        if($Editor){
            foreach($peer in 2..$size){Wait-SillageEditorStartup $processes[$peer] (Join-Path $testRoot "UE-$peer.log")}
        }
        if($size -eq 4){Wait-Party '^BATTLE';Start-PartyPeer 5}
    }
}
$failed=$false
$chosenTerrain=$Crossing
foreach($id in ($processes.Keys|Sort-Object)){
    $proc=$processes[$id]
    if(!$proc.WaitForExit(125000)){throw "Délai pour le joueur $id"}
    $rows=Read-PartyLog $id
    "Peer $id"
    $rows
    if($proc.ExitCode -or !($rows -match '^DONE .*failed=0') -or ($rows -match '^FAIL ')){$failed=$true}
    if($Crossing -eq -1 -and $id -eq 1){
        foreach($line in $rows){if($line -match '^TERRAIN ([1-3]) props=[1-9]'){$chosenTerrain=[int]$Matches[1]}}
    }
    if($Crossing -and $id -le $size -and !($rows -match "^TERRAIN $chosenTerrain props=[1-9]")){
        $failed=$true
        "FAIL wrong or missing prototype for peer $id"
    }
    if($StampedCheckpoint){
        if(!($rows -ceq 'PASS Original stamps in first live view')){$failed=$true}
        if($Mode -eq 'Restore'){
            foreach($receipt in 'Saved copy received instead of current copy','Resumed dummy uses original inscriptions','Resumed power page uses original inscriptions'){
                if(!($rows -ceq "PASS $receipt")){$failed=$true}
            }
            foreach($name in 'restore-dummy','restore-powers'){
                $shot=Get-Item -LiteralPath "$bench\Peer$id\$name.png" -ErrorAction SilentlyContinue
                if(!$shot -or $shot.LastWriteTimeUtc -lt $start -or !$shot.Length){$failed=$true}
            }
        }
    }
    if($LobbyHeroes){
        if(@($rows -match '^PASS Both lobby portraits match the replicated pilots').Count -ne 9){
            $failed=$true
            "FAIL missing lobby acknowledgements for peer $id"
        }
        if(@($rows -match '^PASS Study without spending or changing lobby').Count -ne 6 -or
           !($rows -match '^PASS Different outcomes in lobby') -or !($rows -match '^PASS Combat identities after launch')){
            $failed=$true
            "FAIL missing school or launch acknowledgements for peer $id"
        }
        foreach($view in 'lobby-study','lobby-combat'){
            $capture=Get-Item -LiteralPath "$bench\Peer$id\$view.png" -ErrorAction SilentlyContinue
            if(!$capture -or $capture.LastWriteTimeUtc -lt $start -or !$capture.Length){
                $failed=$true
                "FAIL missing fresh $view for peer $id"
            }
        }
        foreach($hero in 0..8){
            $portrait=Get-Item -LiteralPath "$bench\Peer$id\lobby-hero-$hero.png" -ErrorAction SilentlyContinue
            if(!$portrait -or $portrait.LastWriteTimeUtc -lt $start -or !$portrait.Length){
                $failed=$true
                "FAIL missing fresh lobby hero $hero for peer $id"
            }
        }
    }
    if($Mode -eq 'FenTrial' -and (!($rows -match '^PASS Only owner sees') -or !($rows -match '^PASS Only owner retrieves'))){
        $failed=$true
        "FAIL missing personal bag check for peer $id"
    }
    if($FenRescue){
        $seat=$id-1
        $down=@($rows -match "^BELL seat=$seat step=3 guestDown=1 t=[0-9]+ rescues=0$")
        $rise=@($rows -match "^BELL seat=$seat step=[36] guestDown=0 t=[0-9]+ rescues=1$")
        if($down.Count -ne 1 -or $rise.Count -ne 1 -or !($rows -match '^PASS Bell guest rescued by host$')){
            $failed=$true
            "FAIL missing guest fall or host rescue during bell trial for peer $id"
        }
    }
    if($Mode -eq 'FenTrial' -and $Render){
        if(!($rows -match '^PASS Personal shard balance and remaining pile per seat')){
            $failed=$true
            "FAIL missing personal shard check for peer $id"
        }
        $pick=Get-Item -LiteralPath "$bench\Peer$id\bonus-pick.png" -ErrorAction SilentlyContinue
        if(!$pick -or $pick.LastWriteTimeUtc -lt $start -or
           !($rows -match '^PASS Personal bonus full hand pauses the party') -or !($rows -match '^PASS Personal event skill confirmed once')){
            $failed=$true
            "FAIL missing paused personal offer or receipt for peer $id"
        }
    }
    if($MotionTrace -and $id -le $size){
        $trace=Get-Item -LiteralPath "$bench\Peer$id\motion.csv" -ErrorAction SilentlyContinue
        if(!$trace -or $trace.LastWriteTimeUtc -lt $start -or !$trace.Length -or !($rows -match '^PASS Motion chronology')){
            $failed=$true
            "FAIL missing fresh motion trace for peer $id"
        }else{
            Copy-Item -LiteralPath $trace.FullName -Destination "$motionFolder/Peer$id.csv"
            $rows | Where-Object {$_ -match '^(PASS |FAIL |MOTION |SOLE |DROP|INTERPOLATION |DONE )'} |
                Set-Content -LiteralPath "$motionFolder/Peer$id.log" -Encoding utf8NoBOM
            foreach($picture in 'march-combat','offer','offer-confirmed','offer-edit','party-pause','party-map'){
                $shot=Get-Item -LiteralPath "$bench\Peer$id\$picture.png" -ErrorAction SilentlyContinue
                if($shot -and $shot.LastWriteTimeUtc -ge $start){Copy-Item -LiteralPath $shot.FullName -Destination "$motionFolder/Peer$id-$picture.png"}
            }
        }
    }
}
if($SimLag -and $delay){
    # Let this test's loopback proxy flush its counters before the next run
    # reuses DelayRoom.txt and the two redirected files.
    if(!$delay.WaitForExit(24000)){throw 'Le simulateur de délai ne termine pas'}
    $delay.WaitForExit()
    $summary=Get-Content -LiteralPath Local/Delay.log -Tail 1
    if($delay.ExitCode -or $summary -notmatch '^UDP packets=[1-9]\d* lost=\d+ duplicated=\d+$'){
        throw 'Aucun trafic de test confirmé par le simulateur'
    }
    $summary
}
if($CampaignCase -and $Editor -and (Get-FileHash -LiteralPath "$homeDir\Binaries\Win64\UnrealEditor-Sillage.dll").Hash -ne $image.Hash){
    throw 'Changement de module pendant la prise de groupe.'
}
if($failed){throw 'Un test de jeu a échoué'}
if($MotionTrace){
    & python -B QA/MotionPeers.py $motionFolder --size $size
    if($LASTEXITCODE){throw 'Contrôle des gestes réseau en échec'}
    if($guestDir -eq $homeDir -and (Test-Path -LiteralPath "$homeDir/Sillage/Content/Paks/Sillage-Windows.pak")){
        $version=(Get-Item -LiteralPath "$homeDir/Sillage.exe").VersionInfo.ProductVersion
        if($version){
            & python -X utf8 -B QA/MotionEvidence.py $homeDir --record $motionFolder --kind coop --version $version
            if($LASTEXITCODE){throw 'Identité du paquet non vérifiée'}
        }
    }
}
if($Mode -in 'Profile7','Profile8','Profile9','Profile10','Profile11'){
    & python QA/Profile7.py $Mode
    if($LASTEXITCODE){throw 'Différence entre la sauvegarde initiale et la sauvegarde convertie'}
}
if($Mode -eq 'Guide'){
    $width,$height=if($GuideUHD){3840,2160}else{1280,720}
    if(@($rows -match '^PASS hero controls and techniques fit').Count -ne 18 -or
       @($rows -match '^PASS bilingual combat guide fits').Count -ne 18){throw 'Visite du guide incomplète'}
    $shots=@('talentsHome','talentsHomeFR','guideHome','guideHomeFR','guidePaused','talentsLocked')+@(0..17|ForEach-Object {'topic{0:D2}' -f $_})
    foreach($name in $shots){
        $file=Get-Item -LiteralPath "$bench\Peer94\$name.png"
        if($file.LastWriteTimeUtc -lt $start){throw "Capture périmée $name"}
        $image=[System.Drawing.Bitmap]::new($file.FullName)
        try{
            if($image.Width -ne $width -or $image.Height -ne $height){throw "Résolution incorrecte $name"}
        }finally{$image.Dispose()}
    }
    "PASS $($shots.Count) guide and talent captures at $($width)x$height"
}
