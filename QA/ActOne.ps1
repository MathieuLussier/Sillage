param(
    [string]$Root='Livraison\ActI-Alpha22\Windows',
    [ValidateSet('Solo','Duo','Trio','Four','Directory','Pair','All')][string]$Mode='Solo',
    [ValidateSet('en','fr')][string]$Lang='en',
    [switch]$Editor,[switch]$GearPortraits,[switch]$HeroTour,[switch]$OmegaTour,[switch]$FullHD,[switch]$QHD,[switch]$Wide,[switch]$UHD
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
# Optional checkout-local test root. Never share Room.txt between simultaneous QA builds.
$testRoot="$env:LOCALAPPDATA\Sillage"
$testDirFlag=''
if($env:SILLAGE_QA_LOCAL -eq '1'){
    $testRoot=Join-Path $PWD 'Local/QAProfile'
    $testDirFlag=' -UserDir="'+$testRoot+'"'
}
$windows=(Resolve-Path -LiteralPath $Root).Path
if(!(Test-Path -LiteralPath "$windows\Sillage.exe")){throw 'Lanceur absent'}
$exe="$windows\Sillage.exe"
$prefix=''
if($Editor){
    if($Mode -ne 'Solo' -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'Editor requiert Solo et le profil local isolé'}
    $expected=(Get-Content Config/DefaultGame.ini | Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=',''
    if(!$expected -or (Get-Item -LiteralPath $exe).VersionInfo.ProductVersion -ne $expected){throw 'Version du lanceur'}
    $windows=$PWD.Path
    $exe='F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $prefix='"'+$windows+'\Sillage.uproject" -game '
}
if($Mode -in 'Solo','All'){
    $log="$testRoot\Saved\BancEssai\ActTour\run.log"
    $before=if(Test-Path -LiteralPath $log){@(Get-Content -LiteralPath $log).Count}else{0}
    $width,$height=if($UHD){3840,2160}elseif($Wide){2560,1080}elseif($QHD){2560,1440}elseif($FullHD){1920,1080}else{1280,720}
    $start=[DateTime]::UtcNow
    $params="-SkyTest -ActTour -SkyLang=$Lang -windowed -ForceRes -ResX=$width -ResY=$height -RenderOffscreen -nosound -nosplash -unattended -corelimit=3"
    if($HeroTour -and $OmegaTour){throw 'Exécuter les deux parcours séparément'}
    if($OmegaTour){$params+=" -OmegaTour"}
    if($HeroTour){$params+=" -HeroTour"}
    if($GearPortraits){$params+=" -GearPortraits"}
    $game=Start-Process -FilePath $exe -ArgumentList ($prefix+$params+$testDirFlag) -WorkingDirectory $windows -PassThru -WindowStyle Hidden
    $timeout=if($OmegaTour){360000}else{210000}
    if(!$game.WaitForExit($timeout)){throw "ActTour timeout, PID $($game.Id)"}
    $rows=Get-Content -LiteralPath $log|Select-Object -Skip $before
    $rows
    if($game.ExitCode -or !($rows -match '^DONE .*failed=0') -or ($rows -match '^FAIL ') -or
       !($rows -match '^PASS Act I sealed') -or !($rows -match '^PASS Act I isolated')){throw 'Solo ActTour failed'}
    $captures=@('settings','arrival','gateway','gallery','crypt','treasure','combat','guardian','lich-eyes','lich-rage','finale','results','tree','rival','study','equipment','vault','choices','compare','steam','prison','souls','hazards','hazards-low','reliquary','links','shared','banks','grove','tempest','village','abbey','heart','invitation','annex','pack','pack-low','passives','callings','evolutions','rare-hand','cedar','leaf','tide','night','sun','map','playtest','banner-hand','glossary','brazier','shield-note','map-start','fork')
    $captures+=@('rival-input','brand-before','brand-d3','bag-select','glossary-passives')
    $captures+=@('banner','atelier-armory','atelier-forge','atelier-merchant','atelier-vault','atelier-large','atelier-filters','atelier-paladin','atelier-history','orme','ysilde','seal-selected','vault-moved','gear-comparison')
    $captures+=@('achievements','talent-builds','multi-dismantle')
    $captures+=@('discovery','pin','redrawn','school','merchant','smith','sight','sight-low','tactics')
    foreach($hero in 0..8){$captures+="tree-$hero"}
    $captures+=@('guide-replay','advice','last-stand','history','home-large','picker-large','settings-access','settings-text','settings-effects')
    foreach($hero in 0..8){$captures+="picker-$hero"}
    if($HeroTour){
        $captures+=@('room-portraits','reliquary-owner','reliquary-legend')
        if(@($rows -ceq 'PASS Reliquary and Necromancer in the same preview').Count -ne 2){throw 'Reliquaire du Nécromancien'}
        $fr=[int]($Lang -eq 'fr')
        foreach($hero in 0..8){
            $id=$hero.ToString("00")
            $captures+="powers$id","values$id","artbook$id","artbook$id-b","artbook$id-c"
            if(@($rows -match "^GUIDE class=$hero french=$fr rows=[1-4]$").Count -ne 1){throw "Fiche des pouvoirs $hero"}
        }
        foreach($step in 'Power guide opens from matching hero','Base Act I powers and weapon','Numbers from same hero','Arts wrap to first page','Return to inspected hero'){
            if(@($rows -ceq "PASS $step").Count -ne 9){throw "Visite des héros incomplète · $step"}
        }
        if(@($rows -ceq 'PASS Class arts page and displayed rank').Count -ne 27){throw 'Pages des arts incomplètes'}
        foreach($hero in 0..8){$captures+="paired-empty-$hero","paired-full-$hero"}
        if(@($rows -match '^PASS Portrait with empty outfit').Count -ne 9 -or
           @($rows -match '^PASS Portrait with complete outfit').Count -ne 9){throw 'Contrôle des tenues incomplet'}
        $captures+='hero-seals','hero-arrows','hero-demo'
        foreach($hero in 0..8){$captures+="armory-body-$hero","room-preview-$hero","guide-class-$hero","technique-$hero","coop-options-$hero","dummy-power-$hero","dummy-skill-$hero","hud-face-$hero","score-face-$hero"}
        if(@($rows -match '^PASS Armory used skinned hero').Count -ne 9 -or
           @($rows -match '^PASS Talents show the inspected class').Count -ne 9 -or
           @($rows -match '^PASS HUD identifies current hero').Count -ne 9 -or
           @($rows -match '^PASS Score table identifies current hero').Count -ne 9 -or
           @($rows -match '^PASS Menu body follows inspected class').Count -ne 27 -or
           @($rows -match '^PASS Training uses the selected rig').Count -ne 9 -or
           @($rows -match '^PASS Training cast reached').Count -ne 9 -or
           @($rows -match '^PASS Training technique reached').Count -ne 9 -or
           @($rows -match '^PASS Lobby portrait selects matching seat').Count -ne 9){throw 'HeroTour incomplet'}
    }
    if($OmegaTour){
        $captures+='legion-long','legion-short','legion-large','legion-pickup','legion-wait','orb-open','orb-pair','orb-together','orb-fade'
        $schools=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) 'SchoolText.tsv')
        if($schools.LastWriteTimeUtc -lt $start -or !($rows -match '^PASS All talent descriptions')){throw 'Comparaisons de talents incomplètes'}
        python -X utf8 -B QA/SchoolText.py $schools.FullName --lang $Lang
        if($LASTEXITCODE){throw 'Présentation des talents'}
        foreach($hero in 0..8){
            foreach($book in 1,2){$captures+="talent-$hero-$book","compare-$hero-$book"}
        }
        $cardText=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) 'CardText.tsv')
        $cardLines=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) 'CardLines.tsv')
        if($cardLines.LastWriteTimeUtc -lt $start -or !($rows -match '^PASS Recorded word wrapping')){throw 'Mesure du livre incomplète'}
        $cardTerms=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) 'CardTerms.tsv')
        if($cardTerms.LastWriteTimeUtc -lt $start -or !($rows -match '^PASS Recorded live glossary')){throw 'Lexique incomplet'}
        if($cardText.LastWriteTimeUtc -lt $start -or !($rows -match '^PASS All ranks inspected')){throw 'Texte incomplet'}
        python -X utf8 -B QA/CardText.py $cardText.FullName --lang $Lang
        if($LASTEXITCODE){throw 'Présentation des cartes'}
        python -X utf8 -B QA/ChoiceIcons.py (Split-Path -Parent $log)
        if($LASTEXITCODE){throw 'Pictogrammes de la main'}
        foreach($hand in 0..19){$captures+=('common-{0:D2}' -f $hand)}
        foreach($hero in 0..8){
            foreach($hand in 1..3){$captures+="offer-art-$hero-$hand"}
            foreach($hand in 0..3){$captures+="variant-$hero-$hand"}
        }
        foreach($party in 0..10){$captures+=('victory-party-{0:D2}' -f $party)}
        if(@($rows -ceq 'PASS Final seat drawn only for its owner').Count -ne 44 -or
           @($rows -ceq 'PASS Final party camera cut').Count -ne 11 -or
           !($rows -match '^PASS Ordinary view restored after lineup')){throw 'Contrôle des silhouettes en fin de partie'}
        $captures+='trait-basic','trait-hover','trait-source','trait-dodge','trait-power','trait-forge','trait-long'
        $traits=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) 'Traits.tsv')
        if($traits.LastWriteTimeUtc -lt $start -or !($rows -match '^PASS All inspected traits')){throw 'Règles des traits incomplètes'}
        python -X utf8 -B QA/TraitText.py $traits.FullName --lang $Lang
        if($LASTEXITCODE){throw 'Présentation des conditions, valeurs et plafonds'}
        $records=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) 'Records.tsv')
        if($records.LastWriteTimeUtc -lt $start -or !($rows -match '^PASS All discovery and inventory') -or
           @($rows -ceq 'PASS Chronicles or inventory shows the inspected body').Count -ne 18 -or
           !($rows -match '^PASS Saturation offers a new oath')){throw 'Chroniques et serments incomplets'}
        python -X utf8 -B QA/Records.py (Split-Path -Parent $log) --lang $Lang
        if($LASTEXITCODE){throw 'Cartes découvertes ou déjà obtenues'}
        if(!($rows -match '^PASS Controller confirms exactly one rank') -or
           !($rows -match '^PASS Keyboard restores shortcuts') -or
           !($rows -match '^PASS Controller opens the selected Knight') -or
           !($rows -match '^PASS Read one term on the correct hero') -or
           !($rows -match '^PASS Keyboard cycles the same definitions') -or
           !($rows -match '^PASS Mouse opens a term without canceling') -or
           !($rows -match '^PASS Same lane and points after reading terms') -or
           !($rows -match '^PASS Controller restores original Knight without changing suspended Ranger') -or
           !($rows -match '^PASS Controller closes tree on original hero')){throw 'Parcours manette incomplet'}
        if(@($rows -ceq 'PASS Chronicles read exact equipped copy').Count -ne 3 -or
           @($rows -ceq 'PASS Only the legendary ring unlocks Kindling on this hero').Count -ne 3){
            throw 'Projection de la mauvaise copie dans les Chroniques'
        }
        $captures+='record-ordinary','record-legendary'
        $captures+='pad-pin','pad-folded','pad-held','pad-tree','pad-compare','pad-chronicles','pad-tree-term','key-tree-term','compare-clean','compare-term','pad-save','pad-reset','key-apply','pad-replace'
        $captures+='oath-saturated','oath-0','oath-1','oath-2','record-hidden','record-term'
        foreach($id in 25,29,45,50,51,59){$captures+="record-$id"}
        foreach($hero in 0..8){$captures+="collection-$hero","inventory-$hero"}
        foreach($hand in 4..7){$captures+="variant-8-$hand"}
        python -X utf8 -B QA/OrbFeedback.py (Split-Path -Parent $log)
        if($LASTEXITCODE){throw 'Retour des orbes'}
        foreach($hero in 0..8){
            $captures+="rules-$hero-0","rules-$hero-2","reserve-$hero","stats-$hero","benefits-$hero","native-$hero","arts-$hero","term-$hero"
        }
    }
    $captures+='home','crossing','ford','fork-low','fork-return','hover','lanes','quest','relay','shatter','vesper','wall'
    foreach($index in 2,5,8,11,14,17){$captures+="counter-$index"}
    foreach($style in 0..2){$captures+="figures-$style"}
    foreach($shot in $captures){
        $png=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) "$shot.png")
        if($png.LastWriteTimeUtc -lt $start){throw "Capture périmée $shot"}
        $image=[System.Drawing.Bitmap]::new($png.FullName)
        try{if($image.Width -ne $width -or $image.Height -ne $height){throw "Résolution incorrecte $shot"}}
        finally{$image.Dispose()}
    }
    if($HeroTour){
        python -X utf8 -B QA/HeroPortraits.py (Split-Path -Parent $log) --identity
        if($LASTEXITCODE){throw 'Portraits du sélecteur, de la bannière, du salon ou du héros en jeu'}
    }
    "PASS $($captures.Count) captures ${width}x${height} ($Lang)"
}
# All stays local. Directory and Pair use Epic with a unique QA bucket.
foreach($stage in 'Duo','Trio','Four','Directory','Pair'){
    if($Mode -eq $stage -or ($Mode -eq 'All' -and $stage -in 'Duo','Trio','Four')){
        $test=@{Duo='2';Trio='3';Four='4';Directory='Directory';Pair='Pair'}[$stage]
        & "$PSScriptRoot\Coop.ps1" -Root $windows -Mode $test
    }
}
