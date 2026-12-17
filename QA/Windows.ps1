param(
    [string]$Root='Livraison\Windows',
    [switch]$Profile,
    [ValidateSet('Verify','Keys','Powers','Waves','Silence','Cursor','Legends','Tour','Load','Recovery','FullHD','QHD','UHD','Display','Marathon','PendingSave','PendingLoad','All')][string]$Test='All'
)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
[void](New-Item -ItemType Directory -Force Local)
$rootDir=(Resolve-Path -LiteralPath $Root).Path
$game=Join-Path $rootDir 'Sillage.exe'
if (!(Test-Path -LiteralPath $game)) { throw "Lanceur manquant $game" }
$homes=@("$env:LOCALAPPDATA\Sillage\Saved\BancEssai","$rootDir\Sillage\Saved\BancEssai","$rootDir\Saved\BancEssai")
function Find-BenchLog {
    $logs=foreach($dir in $homes){
        $file=Join-Path $dir 'run.log'
        if(Test-Path -LiteralPath $file){ Get-Item -LiteralPath $file }
    }
    $logs | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
}
# Verify the pixels rendered by the HUD, independently of its internal state.
function Test-CursorImage($Folder,$Start,$Name,$X,$Y,$Radius) {
    $file=Get-Item -LiteralPath (Join-Path $Folder "$Name.png")
    if ($file.LastWriteTimeUtc -lt $Start) { throw "Capture périmée $Name" }
    $image=[System.Drawing.Bitmap]::new($file.FullName)
    try {
        if ($image.Width -ne 3840 -or $image.Height -ne 2160) { throw "Capture hors 4K $Name" }
        $hits=0
        $points=0
        $delta=$Radius*2.4/[math]::Sqrt(2)
        foreach ($dx in -1,1) {
            foreach ($dy in -1,1) {
                $px=[math]::Floor($X+$dx*$delta)
                $py=[math]::Floor($Y+$dy*$delta)
                if ($px -lt 0 -or $py -lt 0 -or $px -ge $image.Width -or $py -ge $image.Height) { continue }
                $points++
                $color=$image.GetPixel($px,$py)
                if ($color.R -gt 235 -and $color.G -gt 215 -and $color.B -lt 85) { $hits++ }
            }
        }
        return ($points -gt 0 -and $hits -eq $points)
    } finally { $image.Dispose() }
}
function Measure-GameLoad($Launcher,[string]$Mode) {
    $gamePath=Join-Path $rootDir 'Sillage\Binaries\Win64\Sillage-Win64-Shipping.exe'
    $timer=[Diagnostics.Stopwatch]::StartNew()
    $gpu=[Diagnostics.PerformanceCounterCategory]::new('GPU Engine')
    $vram=[Diagnostics.PerformanceCounterCategory]::new('GPU Process Memory')
    $three=$ram=$null
    try {
        while(!$Launcher.HasExited -and $timer.Elapsed.TotalSeconds -lt 15) {
            $proc=Get-Process -Name 'Sillage-Win64-Shipping' -ErrorAction SilentlyContinue | Where-Object Path -eq $gamePath | Select-Object -First 1
            if($proc) {
                $label="pid_$($proc.Id)_*"
                # Windows may enumerate a temporary integrated GPU before the
                # renderer opens the discrete adapter. Wait for real allocations.
                $ready=foreach ($name in ($gpu.GetInstanceNames() -like ($label+'eng_0_engtype_3D'))) {
                    $prefix=$name -replace '_eng_\d+_engtype_3D$',''
                    $probe=$null
                    try {
                        $probe=[Diagnostics.PerformanceCounter]::new('GPU Process Memory','Dedicated Usage',$prefix,$true)
                        $bytes=$probe.NextValue()
                        if ($bytes -gt 32MB) {[pscustomobject]@{Name=$name; Prefix=$prefix; Bytes=$bytes}}
                    } catch {continue} finally {if($probe){$probe.Dispose()}}
                }
                $active=$ready | Sort-Object Bytes -Descending | Select-Object -First 1
                if($active) { $engine=$active.Name; $instance=$active.Prefix; break }
            }
            Start-Sleep -Milliseconds 300
        }
        if (!$engine -or !$instance) {throw 'Compteurs GPU indisponibles'}
        $three=[Diagnostics.PerformanceCounter]::new('GPU Engine','Utilization Percentage',$engine,$true)
        $ram=[Diagnostics.PerformanceCounter]::new('GPU Process Memory','Dedicated Usage',$instance,$true)
        $null=$three.NextValue()
        $last=$proc.TotalProcessorTime.TotalSeconds
        $before=$timer.Elapsed.TotalSeconds
        $samples=while(!$proc.WaitForExit(500) -and $timer.Elapsed.TotalSeconds -lt 90) {
            $proc.Refresh()
            $cpu=$proc.TotalProcessorTime.TotalSeconds
            $now=$timer.Elapsed.TotalSeconds
            try {
                $usage=$three.NextValue()
                $memory=$ram.NextValue()
            } catch {
                if($proc.WaitForExit(600)){ break }
                throw
            }
            [pscustomobject]@{
                elapsed=[Math]::Round($now,2)
                cpuCores=[Math]::Round(($cpu-$last)/($now-$before),2)
                gpu3DPct=[Math]::Round($usage,1)
                vramMiB=[Math]::Round($memory/1MB)
                rssMiB=[Math]::Round($proc.WorkingSet64/1MB)
            }
            $last=$cpu
            $before=$now
        }
        $samples | Export-Csv "Local\Counters-$Mode.csv"
    } finally {
        if ($three) {$three.Dispose()}
        if ($ram) {$ram.Dispose()}
    }
}
function Invoke-SillageTrial([string]$Mode){
    $before=Find-BenchLog
    $lines=if($before){@(Get-Content -LiteralPath $before.FullName).Count}else{0}
    $arg= switch($Mode){
        'PendingSave' {'-SkyPendingSave -ResX=1280 -ResY=720'}
        'PendingLoad' {'-SkyPendingLoad -ResX=1280 -ResY=720'}
        'Marathon' {'-SkyMarathon -ResX=1280 -ResY=720'}
        'FullHD' {'-SkyBench -ResX=1920 -ResY=1080'}
        'QHD' {'-SkyBench -ResX=2560 -ResY=1440'}
        'UHD' {'-SkyBench -ResX=3840 -ResY=2160'}
        'Display' {'-SkyDisplay -ResX=1280 -ResY=720'}
        'Verify' {'-SkyVerify -ResX=1280 -ResY=720'}
        'Tour' {'-SkyTour -ResX=1600 -ResY=900'}
        'Legends' {'-SkyLegends -ResX=1920 -ResY=1080'}
        'Cursor' {'-SkyCursor -ResX=3840 -ResY=2160'}
        'Silence' {'-SkySilence -ResX=1920 -ResY=1080'}
        'Waves' {'-SkyWaves -ResX=1600 -ResY=900'}
        'Powers' {'-SkyPowers -ResX=1600 -ResY=900'}
        'Keys' {'-SkyKeys -ResX=1280 -ResY=720'}
        default {'-ResX=1280 -ResY=720'}
    }
    if($Mode -eq 'Recovery'){
        # Only damage the expendable, explicitly isolated QA copy, never a real save.
        if(!$before -or $before.Directory.Name -ne 'BancEssai'){throw 'Tester Verify puis Load avant Recovery.'}
        $candidates=foreach($letter in 'A','B'){
            $file=Join-Path $before.Directory.FullName "$letter.sav"
            $bytes=[IO.File]::ReadAllBytes($file)
            if($bytes.Length -lt 128 -or [BitConverter]::ToUInt32($bytes,0) -ne 0x454C4953){throw 'Profil de test invalide'}
            [PSCustomObject]@{ File=$file; Serial=[BitConverter]::ToUInt64($bytes,8); Bytes=$bytes }
        }
        $newest=$candidates | Sort-Object Serial -Descending | Select-Object -First 1
        [IO.File]::WriteAllBytes(($newest.File+'.intact'),$newest.Bytes)
        [IO.File]::WriteAllBytes($newest.File,[byte[]]$newest.Bytes[0..41])
    }
    Write-Output "---- $Mode : $game ----"
    $start=[DateTime]::UtcNow
    $process=Start-Process -FilePath $game -WorkingDirectory $rootDir -ArgumentList "-SkyTest -windowed -ForceRes -unattended -nosplash $arg" -WindowStyle Hidden -PassThru
    if($Profile -and $Mode -in 'FullHD','QHD','UHD','Marathon'){
        try {Measure-GameLoad $process $Mode} catch {Write-Warning $_}
    }
    if(!$process.WaitForExit(150000)){ throw 'Temps limite dépassé' }
    if($process.ExitCode){ throw "Erreur $($process.ExitCode)" }
    $log=Find-BenchLog
    if(!$log -or $log.LastWriteTimeUtc -lt $start){throw 'Journal du jeu introuvable'}
    if($before -and $log.FullName -ne $before.FullName){$lines=0}
    $rows=Get-Content -LiteralPath $log.FullName | Select-Object -Skip $lines
    $rows
    $rows | Set-Content -LiteralPath "Local\Windows-$Mode.log"
    if(!($rows -match 'DONE .*failed=0') -or $rows -match '^FAIL '){ throw 'Échec des contrôles internes' }
    if($Mode -in 'Recovery','Load' -and !($rows -match 'PASS persistence')){ throw 'La reprise a échoué' }
    if($Mode -eq 'Recovery' -and !($rows -match 'bad=1')){throw 'Copie altérée non détectée'}
    if($Mode -eq 'PendingLoad') {
        $expected=Get-Content Local/Windows-PendingSave.log | Where-Object {$_ -match '^OFFER '}
        if(!$expected -or $rows -notcontains $expected){throw 'Les trois choix ont changé lors de la reprise'}
    }
    if($Mode -eq 'FullHD' -and !($rows -match 'BENCH 1920x1080')){throw 'Résolution 1080p non obtenue'}
    if($Mode -eq 'QHD' -and !($rows -match 'BENCH 2560x1440')){throw 'Résolution 1440p non obtenue'}
    if($Mode -eq 'UHD' -and !($rows -match 'BENCH 3840x2160')){throw 'Résolution 4K non obtenue'}
    if($Mode -eq 'Cursor') {
        Add-Type -AssemblyName System.Drawing
        $folder=$log.DirectoryName
        if(!(Test-CursorImage $folder $start cursorIdle (3840*.42) (2160*.47) 22) -or
           !(Test-CursorImage $folder $start cursorSweep (3840*.65) (2160*.58) 28.58) -or
           !(Test-CursorImage $folder $start cursorAim (3840*.65) (2160*.58) 18) -or
            (Test-CursorImage $folder $start cursorPause (3840*.65) (2160*.58) 22) -or
           !(Test-CursorImage $folder $start cursorPower (3840*.55) (2160*.46) 22) -or
           !(Test-CursorImage $folder $start cursorEdge 3839 1 22)) { throw 'Réticule 4K incorrect' }
        'PASS 4K cursor pixels in six captures' | Tee-Object -FilePath Local/Windows-Cursor.log -Append
    }
    if($Mode -eq 'Display' -and !($rows -match '^PASS returned after resizes')){throw 'Changement de résolution incomplet'}
    Write-Output ("Journal {0}, durée du processus {1:n2} s" -f $log.FullName,([DateTime]::UtcNow-$start).TotalSeconds)
}
if ($Test -eq 'All'){ foreach($mode in @('Verify','Load','Recovery','Keys','Powers','Waves','Silence','Cursor','Legends','Tour','Display','FullHD','QHD','UHD','Marathon','PendingSave','PendingLoad')){Invoke-SillageTrial $mode} }
else {Invoke-SillageTrial $Test}
