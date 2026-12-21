param(
    [string]$Root='Livraison\ActI-Alpha25\Windows',
    [ValidateSet('First','Sample','All','Batch','Perf','Combat')][string]$Mode='First',
    [string[]]$Case=@('H8'),
    [ValidateSet('Game','Profile')][string]$View='Game',
    [ValidateSet('Legacy','Current','Both')][string]$Path='Both',
    [ValidateRange(0,2)][int]$Quality=2,
    [switch]$Capture,[switch]$Editor,[switch]$UHD,
    [switch]$HeroCombat,[switch]$HeroActions,[switch]$Carnage,[switch]$SkinTrace,
    [ValidateRange(60,7200)][int]$BatchTimeoutSeconds=1200
)
# Sequential, isolated fixtures. Video capture is opt-in and mutually
# exclusive with performance timing. Existing recordings remain local.
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($Mode -eq 'Perf' -and ($Capture -or $View -ne 'Game')){throw 'Use Game without Capture to measure performance'}
if($UHD -and $Mode -ne 'Perf'){throw 'Use UHD with Perf only'}
if($Mode -eq 'Batch' -and !$PSBoundParameters.ContainsKey('Path')){$Path='Current'}
$models=@(0..8 | ForEach-Object {"H$_"})+@('Legion')+@(0..24 | ForEach-Object {"F$_"})+
    @('Bestiary20','Crown','Sentinel','Lantern')+@(1..8 | ForEach-Object {"Breed$_"})+
    @('F16B9','F16B10','F17B9','F17B10','F18B9','F18B10')+
    @(0..5 | ForEach-Object {"Elite$_"})+@('Wall','Entrance','Echo')+
    @(0,1,4,5,6,10,12 | ForEach-Object {"Spawn$_"})+
    @('Elite6','Elite7','Fallen14','Fallen12','Fallen5','Crow','Toad','Wings','Moth','Rook')
if($models.Count -ne 79){throw 'MotionScene.h fixture count mismatch'}
if($HeroActions -and ($HeroCombat -or $Mode -notin 'Sample','Batch')){throw 'HeroActions uses a separate Sample or Batch'}
if($SkinTrace -and ($Mode -ne 'Batch' -or $Path -eq 'Legacy' -or !($HeroCombat -or $HeroActions))){throw 'SkinTrace needs a Current Batch with HeroActions or HeroCombat'}
if($Carnage -and !($HeroCombat -or $Mode -eq 'Combat')){throw 'Carnage needs live combat'}
if($HeroCombat -or ($HeroActions -and $Mode -eq 'Batch')){
    if($Mode -ne 'Batch'){throw 'Use -HeroCombat with Batch'}
    $models=$models[0..8]
}
$targets=switch($Mode){
    First {'H8','H1','H0','F0','Legion','F4','F20'}
    Sample {$Case}
    All {$models}
    Batch {'H0'}
    Perf {'Duel','Court','Pool'}
    Combat {$Case}
}
$paths=if($Path -eq 'Both'){'Legacy','Current'}else{$Path}
$prefix=''
if($Editor){
    . "$PSScriptRoot/EditorStudy.ps1"
    $directory=(Resolve-Path -LiteralPath $Root).Path
    $testRoot=(New-Item -ItemType Directory -Path ("Local/Phase6/Motion/"+[guid]::NewGuid().ToString("N"))).FullName
    $study=New-SillageEditorStudy -ProjectRoot $directory -Study "Motion-$Mode-$Path" -ProfileRoot $testRoot
    $exe=$study.Launcher
    $prefix=$study.Prefix+'-UserDir="'+$testRoot+'" '
    $folder=Join-Path $testRoot 'Saved/BancEssai/ActReel'
}else{
    $directory=(Resolve-Path -LiteralPath $Root).Path
    $exe=Join-Path $directory 'Sillage.exe'
    $testRoot=Join-Path $env:LOCALAPPDATA 'Sillage'
    if($env:SILLAGE_QA_LOCAL -eq '1'){
        $testRoot=Join-Path $PWD 'Local/QAProfile/Motion'
        $prefix='-UserDir="'+$testRoot+'" '
    }
    $folder=Join-Path $testRoot 'Saved\BancEssai\ActReel'
}
if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw "Missing executable $exe"}
$log=Join-Path $folder 'run.log'
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$dest=(New-Item -ItemType Directory -Path "Local/A191/Motion/$stamp-$Mode-$View-Q$Quality" -Force).FullName
"Output $dest"
function Wait-MotionBatch([System.Diagnostics.Process]$Child,[datetime]$Started){
    # Don't read or lock run.log while Unreal is appending. A CSV appears
    # only after the last frame of its case. Keep the actual runtime bounded.
    $clock=[System.Diagnostics.Stopwatch]::StartNew()
    $completed=0
    while(!$Child.HasExited){
        $remaining=$BatchTimeoutSeconds*1000-$clock.ElapsedMilliseconds
        if($remaining -le 0){
            throw "Motion batch timeout after ${BatchTimeoutSeconds}s, $completed/$($models.Count) cases observed. Check PID $($Child.Id) before reusing ActReel."
        }
        if($Child.WaitForExit([int][math]::Min([long]15000,[long]$remaining))){break}
        while($completed -lt $models.Count){
            $file=Get-Item -LiteralPath (Join-Path $folder ('motionBatch{0:D2}.csv' -f $completed)) -ErrorAction SilentlyContinue
            if(!$file -or !$file.Length -or $file.LastWriteTimeUtc -lt $Started){break}
            ++$completed
        }
        "Batch $completed/$($models.Count) traces after $([int]$clock.Elapsed.TotalSeconds)s"
    }
}
function Save-MotionBatch([string[]]$Lines,[datetime]$Started,[string]$PassName){
    $Lines | Set-Content -LiteralPath "$dest/Batch-$PassName.log" -Encoding utf8NoBOM
    $moments=12,35,62,96,115,132,146,183,217,236,277,304
    $report=[System.Collections.Generic.List[string]]::new()
    $report.Add('case,shot,frame,y_min,y_max,mean_absolute_change,issue')
    $alerts=0
    $first=-1
    $id=0
    for($j=0;$j -lt $Lines.Count;++$j){
        if($Lines[$j] -match '^MOTION case=(\d+) '){
            if($first -ge 0 -or [int]$Matches[1] -ne $id){throw "Unexpected case $id"}
            $first=$j
        }
        if($Lines[$j] -notmatch '^BATCH end=(\d+) failed=0'){continue}
        if($first -lt 0 -or [int]$Matches[1] -ne $id){throw "Missing batch boundary $id"}
        $block=$Lines[$first..$j]
        $captures=@($block -cmatch '^CAPTURE motionBatch')
        if(!($block -match '^PASS Motion fixtures rendered') -or !($block -match '^PASS Motion trace integrity') -or
            !($block -match '^MOTION trace=\d+ overflow=0 invalid=0 ') -or $captures.Count -ne $moments.Count){throw "Incomplete case $id"}
        $out=Join-Path $dest "$($models[$id])-$PassName"
        $block | Set-Content -LiteralPath "$out.log" -Encoding utf8NoBOM
        $source=Join-Path $folder ('motionBatch{0:D2}' -f $id)
        $trace=Get-Item -LiteralPath "$source.csv"
        if($trace.LastWriteTimeUtc -lt $Started -or !$trace.Length){throw "Stale trace $id"}
        Copy-Item -LiteralPath $trace.FullName -Destination "$out.csv"
        if($SkinTrace -and $PassName -eq 'Current'){
            $skin=Get-Item -LiteralPath "$source.skin"
            if($skin.LastWriteTimeUtc -lt $Started -or !$skin.Length -or !($block -match '^PASS Motion skin rows')){
                throw "Missing or stale material rows $id"
            }
            Copy-Item -LiteralPath $skin.FullName -Destination "$out.skin"
        }
        foreach($n in 0..11){
            $expected='motionBatch{0:D2}_{1:D2}' -f $id,$n
            $frame=24+361*$id+$moments[$n]
            if($captures[$n] -cnotmatch "^CAPTURE $expected page=\d+ frame=$frame "){throw "Wrong shot order or frame $id/$n"}
            $shot=Get-Item -LiteralPath ('{0}_{1:D2}.png' -f $source,$n)
            if($shot.LastWriteTimeUtc -lt $Started -or !$shot.Length){throw "Stale frame $id/$n"}
            $header=[byte[]]::new(24)
            $stream=$shot.OpenRead()
            try{$stream.ReadExactly($header,0,24)}finally{$stream.Dispose()}
            # PNG signature, IHDR chunk and expected big-endian 1280 x 720.
            if([BitConverter]::ToString($header) -ne '89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52-00-00-05-00-00-00-02-D0'){
                throw "Invalid PNG or wrong resolution $id/$n"
            }
        }
        $stats=ffmpeg -loglevel error -xerror -y -threads 2 -framerate 1 -i "$($source)_%02d.png" -vf 'scale=480:270,format=yuvj420p,signalstats,metadata=print:file=-,tile=4x3' -frames:v 1 -q:v 2 -threads 2 -update 1 "$out.jpg"
        $minima=@($stats -cmatch '^lavfi.signalstats.YMIN=' -replace '^.*=')
        $maxima=@($stats -cmatch '^lavfi.signalstats.YMAX=' -replace '^.*=')
        $changes=@($stats -cmatch '^lavfi.signalstats.YDIF=' -replace '^.*=')
        if($minima.Count -ne 12 -or $maxima.Count -ne 12 -or $changes.Count -ne 12){throw "Decode failed $id"}
        foreach($n in 0..11){
            $issue=if([int]$maxima[$n]-[int]$minima[$n] -lt 4){'flat'}elseif($n -and [double]$changes[$n] -eq 0){'repeat'}else{''}
            if($issue){++$alerts;Write-Warning "$($models[$id]) $PassName shot $n needs review ($issue)"}
            $report.Add("$($models[$id]),$n,$(24+361*$id+$moments[$n]),$($minima[$n]),$($maxima[$n]),$($changes[$n]),$issue")
        }
        $first=-1
        ++$id
    }
    $report | Set-Content -LiteralPath "$dest/Captures-$PassName.csv" -Encoding utf8NoBOM
    if($id -ne $models.Count){throw "Incomplete batch $id/$($models.Count)"}
    "Batch $PassName complete, $id cases and $($id*12) frames, $alerts images to review"
}
$width,$height=if($UHD){3840,2160}else{1280,720}
foreach($name in $targets){
    $id=[Array]::IndexOf($models,$name)
    $crowd=0
    if($Mode -eq 'Perf'){
        $id=8
        $crowd=@{Duel=1;Court=43;Pool=180}[$name]
    }
    if($id -lt 0 -or ($Mode -eq 'Combat' -and $id -gt 8)){throw "Invalid fixture $name for $Mode"}
    foreach($pass in $paths){
        $count=if(Test-Path -LiteralPath $log){@(Get-Content -LiteralPath $log).Count}else{0}
        $flags=$prefix+"-SkyTest -ActReel -MotionStudy -MotionCase=$id -MotionQuality=$Quality -windowed -ForceRes -ResX=$width -ResY=$height -RenderOffscreen -nosound -nosplash -unattended -corelimit=3"
        if($View -eq 'Profile'){$flags+=' -MotionProfile'}
        if($pass -eq 'Legacy'){$flags+=' -LegacyMotion'}
        if($Mode -eq 'Perf'){$flags+=" -MotionPerf -MotionCrowd=$crowd"}
        if($Mode -eq 'Batch'){$flags+=' -MotionAll -NoVSync'}
        if($HeroActions){$flags+=' -MotionActions';if($Mode -eq 'Batch'){$flags+=' -MotionHeroes'}}
        if($SkinTrace -and $pass -eq 'Current'){$flags+=' -MotionSkinTrace'}
        if($Carnage){$flags+=' -MotionCarnage'}
        if($HeroCombat){$flags+=' -MotionHeroes -MotionCombat'}
        if($Mode -eq 'Combat'){$flags+=' -MotionCombat'}
        if($Capture){$flags+=' -MotionCapture'}
        $base=Join-Path $dest "$name-$pass"
        "Measuring $name $pass"
        $start=[DateTime]::UtcNow
        if($Editor){
            $engineLog=Join-Path $testRoot ("UE-"+[guid]::NewGuid().ToString('N')+'.log')
            $flags+=' -abslog="'+$engineLog+'"'
        }
        $process=Start-Process -FilePath $exe -ArgumentList $flags -WorkingDirectory $directory -WindowStyle Hidden -PassThru
        if($Editor){Wait-SillageEditorStartup $process $engineLog}
        if($Mode -eq 'Batch'){Wait-MotionBatch $process $start}
        elseif(!$process.WaitForExit(210000)){throw "Timeout PID $($process.Id)"}
        if($Editor){Assert-SillageEditorStudy $study}
        $rows=@(Get-Content -LiteralPath $log | Select-Object -Skip $count)
        if($Mode -eq 'Batch'){
            if($process.ExitCode -or ($rows -match '^FAIL ') -or !($rows -match '^DONE .*failed=0')){
                $rows | Where-Object {$_ -match '^(FAIL|DONE|BATCH)'}
                throw "Motion batch failed $base"
            }
            if($HeroCombat -and @($rows -match '^MOTION case=\d+ .* combat=1 capture=12').Count -ne 9){throw 'Missing hero combat cases'}
            Save-MotionBatch -Lines $rows -Started $start -PassName $pass
            continue
        }
        $rows | Set-Content -LiteralPath "$base.log" -Encoding utf8NoBOM
        $rows | Where-Object {$_ -match '^(MOTION|MACHINE|PERF|FAIL|DONE)'}
        if($process.ExitCode -or ($rows -match '^FAIL ') -or !($rows -match '^DONE .*failed=0') -or
            !($rows -match '^PASS Motion fixtures rendered') -or !($rows -match "^MOTION case=$id ")){throw "Motion failed $base"}
        if($Mode -eq 'Perf'){
            if(!($rows -match '^PASS Motion load') -or !($rows -match '^PERF metric=stage_ms n=300 ')){throw "Missing load timing $base"}
            continue
        }
        $trace=Get-Item -LiteralPath "$folder\motion.csv"
        if($trace.LastWriteTimeUtc -lt $start -or !$trace.Length){throw "Stale trace $base"}
        Copy-Item -LiteralPath $trace.FullName -Destination "$base.csv"
        if(!$Capture){continue}
        foreach($i in 0..179){
            $shot=Get-Item -LiteralPath ('{0}\motion{1:D4}.png' -f $folder,$i)
            if($shot.LastWriteTimeUtc -lt $start -or !$shot.Length){throw "Stale frame $i"}
        }
        $audio=Get-Item -LiteralPath "$folder\motion.pcm"
        if($audio.LastWriteTimeUtc -lt $start -or $audio.Length -ne 768000){throw 'Missing motion audio'}
        ffmpeg -loglevel error -y -framerate 30 -i "$folder\motion%04d.png" -f s16le -ar 32000 -ac 2 -i $audio.FullName -t 6 -c:v libx264 -threads 3 -preset fast -crf 16 -pix_fmt yuv420p -c:a aac -b:a 192k -movflags +faststart "$base.mp4"
    }
    if($Capture -and $Path -eq 'Both' -and $Mode -ne 'Batch'){
        ffmpeg -loglevel error -y -i "$dest\$name-Legacy.mp4" -i "$dest\$name-Current.mp4" -filter_complex '[0:v][1:v]hstack=inputs=2[v]' -map '[v]' -map '1:a' -c:a copy -c:v libx264 -threads 3 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart "$dest\$name-AB.mp4"
    }
}
if(!$Editor -and (Test-Path -LiteralPath "$directory/Sillage/Content/Paks/Sillage-Windows.pak")){
    $version=(Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
    $kind=if($Carnage){'carnage'}elseif($HeroCombat){'combat'}elseif($HeroActions){'actions'}elseif($Mode -eq 'Perf'){'perf'}elseif($Mode -eq 'Batch'){'full'}else{'sample'}
    if($version){
        python -X utf8 -B QA/MotionEvidence.py $directory --record $dest --kind $kind --version $version
    }
}
