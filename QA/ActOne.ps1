param(
    [string]$Root='Livraison\ActI-Alpha20-3\Windows',
    [ValidateSet('Solo','Duo','Trio','Four','Directory','Pair','All')][string]$Mode='Solo',
    [ValidateSet('en','fr')][string]$Lang='en',
    [switch]$GearPortraits,[switch]$FullHD,[switch]$QHD,[switch]$Wide,[switch]$UHD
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
if($Mode -in 'Solo','All'){
    $log="$testRoot\Saved\BancEssai\ActTour\run.log"
    $before=if(Test-Path -LiteralPath $log){@(Get-Content -LiteralPath $log).Count}else{0}
    $width,$height=if($UHD){3840,2160}elseif($Wide){2560,1080}elseif($QHD){2560,1440}elseif($FullHD){1920,1080}else{1280,720}
    $start=[DateTime]::UtcNow
    $params="-SkyTest -ActTour -SkyLang=$Lang -windowed -ForceRes -ResX=$width -ResY=$height -RenderOffscreen -nosound -nosplash -unattended -corelimit=3"
    if($GearPortraits){$params+=" -GearPortraits"}
    $game=Start-Process -FilePath "$windows\Sillage.exe" -ArgumentList ($params+$testDirFlag) -WorkingDirectory $windows -PassThru -WindowStyle Hidden
    if(!$game.WaitForExit(210000)){throw "ActTour timeout, PID $($game.Id)"}
    $rows=Get-Content -LiteralPath $log|Select-Object -Skip $before
    $rows
    if($game.ExitCode -or !($rows -match '^DONE .*failed=0') -or ($rows -match '^FAIL ') -or
       !($rows -match '^PASS Act I sealed') -or !($rows -match '^PASS Act I isolated')){throw 'Solo ActTour failed'}
    $captures=@('settings','arrival','gateway','gallery','crypt','treasure','combat','guardian','finale','results','tree','rival','study','equipment','vault','choices','compare','steam','prison','souls','hazards','hazards-low','reliquary','links','shared','banks','grove','tempest','village','abbey','heart','invitation','annex','pack','pack-low','passives','callings','evolutions','rare-hand','cedar','leaf','tide','night','sun','map','playtest','banner-hand','glossary','brazier','shield-note','map-start','fork')
    $captures+='rival-input'
    $captures+=@('banner','atelier-armory','atelier-forge','atelier-merchant','atelier-vault','atelier-large','atelier-filters','atelier-paladin','atelier-history','orme','ysilde','seal-selected','vault-moved','gear-comparison')
    $captures+=@('achievements','talent-builds','multi-dismantle')
    $captures+=@('discovery','pin','redrawn','school','merchant','smith','sight','sight-low','tactics')
    foreach($hero in 0..8){$captures+="tree-$hero"}
    $captures+=@('guide-replay','advice','last-stand','history','home-large','picker-large','settings-access','settings-text','settings-effects')
    foreach($hero in 0..8){$captures+="picker-$hero"}
    foreach($style in 0..2){$captures+="figures-$style"}
    foreach($shot in $captures){
        $png=Get-Item -LiteralPath (Join-Path (Split-Path -Parent $log) "$shot.png")
        if($png.LastWriteTimeUtc -lt $start){throw "Capture périmée $shot"}
        $image=[System.Drawing.Bitmap]::new($png.FullName)
        try{if($image.Width -ne $width -or $image.Height -ne $height){throw "Résolution incorrecte $shot"}}
        finally{$image.Dispose()}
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
