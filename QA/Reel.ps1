param(
    [string]$Root='Livraison\ActI-Alpha21\Windows',
    [ValidateSet('Watch','Steps','Places','Performance')][string]$Mode='Watch',
    [ValidateSet('en','fr')][string]$Lang='fr',
    [switch]$ScoreStudy,
    [switch]$Editor,
    [switch]$UHD
)
# Developer tool only. No audio device, editor or capture software in the game.
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$windows=(Resolve-Path -LiteralPath $Root).Path
$profile=(New-Item -ItemType Directory -Path ("Local/Reel/"+[guid]::NewGuid().ToString("N")) -Force).FullName
$folder=Join-Path $profile 'Saved/BancEssai/ActReel'
"Reel: $folder"
$dest="Local/A191/Reel-$Mode.mp4"
[void](New-Item -Type Directory -Force Local/A191)
$log="$folder\run.log"
$count=if(Test-Path -LiteralPath $log){@(Get-Content -LiteralPath $log).Count}else{0}
if($UHD -and $Mode -ne 'Performance'){throw 'Use -UHD with -Mode Performance'}
$width,$height=if($UHD){3840,2160}else{1280,720}
$flags="-SkyTest -ActReel -SkyLang=$Lang -windowed -ForceRes -ResX=$width -ResY=$height -RenderOffscreen -nosound -nosplash -unattended -corelimit=3"
$flags+=' -UserDir="'+$profile+'"'
if($ScoreStudy){$flags+=' -ScoreStudy'}
if($Mode -eq 'Performance'){$flags+=' -MeasureRun'}
if($Mode -eq 'Steps'){$flags+=' -FeetStudy -NoPanels'}
if($Mode -eq 'Places'){$flags+=' -VistaStudy -NoPanels'}
$launcher="$windows\Sillage.exe"
if($Editor){
    . "$PSScriptRoot/EditorStudy.ps1"
    $study=New-SillageEditorStudy -ProjectRoot $windows -Study "Reel-$Mode" -ProfileRoot $profile
    $launcher=$study.Launcher
    $engineLog=Join-Path $profile 'UE.log'
    $flags=$study.Prefix+$flags+' -abslog="'+$engineLog+'"'
    $dest=Join-Path $profile "Reel-$Mode.mp4"
}
$start=[DateTime]::UtcNow
$game=Start-Process -FilePath $launcher -ArgumentList $flags -WorkingDirectory $windows -PassThru -WindowStyle Hidden
if($Editor){Wait-SillageEditorStartup $game $engineLog}
if(!$game.WaitForExit(150000)){throw "Timeout PID $($game.Id)"}
if($Editor){Assert-SillageEditorStudy $study}
$rows=Get-Content -LiteralPath $log | Select-Object -Skip $count
$rows | Where-Object {$_ -notmatch '^CAPTURE'}
if($game.ExitCode -or ($rows -match '^FAIL ') -or !($rows -match '^DONE .*failed=0') -or
   !($rows -match '^PASS Reel audio') -or !($rows -match '^PASS Act I reel')){throw 'ActReel failed'}
if($Mode -eq 'Performance'){
    $names=@('scene','party','score')
    if($ScoreStudy){$names+='journey','places','contacts','echoes'}
    foreach($name in $names){
        $take=Get-Item -LiteralPath "$folder/$name.pcm"
        if(!$take.Length -or $take.LastWriteTimeUtc -lt $start){throw "Stale $name"}
    }
    return
}
if($Mode -eq 'Steps' -and !($rows -match '^PASS Foot contact')){throw 'Missing steps'}
foreach($i in 0..239){
    $shot=Get-Item -LiteralPath ('{0}\shot{1:D4}.png' -f $folder,$i)
    if($shot.LastWriteTimeUtc -lt $start -or !$shot.Length){throw "Stale frame $i"}
}
$pcm=Get-Item -LiteralPath "$folder\scene.pcm"
if($pcm.LastWriteTimeUtc -lt $start -or $pcm.Length -ne 1024000){throw 'Missing audio'}
ffmpeg -loglevel error -y -framerate 30 -i "$folder\shot%04d.png" -f s16le -ar 32000 -ac 2 -i $pcm.FullName -t 8 -c:v libx264 -threads 3 -preset fast -crf 17 -pix_fmt yuv420p -c:a aac -b:a 192k -movflags +faststart $dest
Get-Item -LiteralPath $dest | Select-Object Name,Length
