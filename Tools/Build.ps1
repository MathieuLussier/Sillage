param([ValidateSet('Editor','Bake','Ship','Play','Cook','Package','QA')][string]$Step='Editor',
    [string]$UE='C:\Program Files\Epic Games\UE_5.9',[string]$ArgsGame='',[string]$Output='Livraison',[switch]$IncrementalCook,[switch]$DiskCookCache)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$project = (Resolve-Path Sillage.uproject).Path
$b = Join-Path $UE 'Engine\Build\BatchFiles'
$editor = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor.exe'
$cmd = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
function Test-ReaperMaterialCurrent {
    $asset=Get-Item -LiteralPath 'Content/Fleet/M_ReaperGalaxy.uasset' -ErrorAction SilentlyContinue
    if(!$asset -or !$asset.Length){return $false}
    foreach($file in 'Art/ReaperGalaxy.ush','Source/Sillage/ReaperBake.inl','Source/Sillage/SkyBakeCommandlet.cpp'){
        if((Get-Item -LiteralPath $file).LastWriteTimeUtc -gt $asset.LastWriteTimeUtc){return $false}
    }
    return $true
}
function Update-ReaperMaterial {
    # Only run immediately after a successful editor build. Older commandlets
    # ignore an unknown filter and could regenerate unrelated assets.
    if(Test-ReaperMaterialCurrent){return}
    & $cmd "$project" -run=SkyBake -ReaperOnly -unattended -nop4 -NullRHI -nosound -stdout -NoSplash
    if($LASTEXITCODE -or !(Test-ReaperMaterialCurrent)){throw 'Matériau du Faucheur absent ou périmé'}
}
switch ($Step) {
 Editor {
    & "$b\Build.bat" SillageEditor Win64 Development "$project" -WaitMutex -MaxParallelActions=8
    if($LASTEXITCODE){exit $LASTEXITCODE}
    Update-ReaperMaterial
 }
 Ship { & "$b\Build.bat" Sillage Win64 Shipping "$project" -WaitMutex -MaxParallelActions=8 }
 Bake {
    # A full rebuild also writes all six meshes for every hero.
    $stage=Join-Path $PWD ('Local/Motion/'+[guid]::NewGuid().ToString('N'))
    [void](New-Item -ItemType Directory -Path $stage)
    python -X utf8 -B Art/HeroBank.py --plan-bake $stage --rebuild
    if($LASTEXITCODE){throw 'Contrôle des héros avant reconstruction'}
    & $cmd "$project" -run=SkyBake -unattended -nop4 -NullRHI -nosound -stdout -NoSplash
    if($LASTEXITCODE){throw "Reconstruction interrompue. Sauvegarde $stage/BeforeBake"}
    & $cmd "$project" -run=SkyBake -MotionCheck -unattended -nop4 -NullRHI -nosound -stdout -NoSplash *> "$stage/MotionCheck.log"
    if($LASTEXITCODE){throw "Relecture interrompue. Sauvegarde $stage/BeforeBake"}
    python -X utf8 -B QA/MotionReadback.py "$stage/MotionCheck.log" --record
 }
 Play { Start-Process -FilePath $editor -ArgumentList ("`"$project`" -game -nosplash " + $ArgsGame); exit 0 }
 QA { & $cmd "$project" -game -windowed -ResX=1280 -ResY=720 -nosplash -unattended -SkyTest -stdout @($ArgsGame.Split(' ',[System.StringSplitOptions]::RemoveEmptyEntries)) }
 default {
    python -X utf8 -B Art/HeroBank.py --check-bake
    if($LASTEXITCODE){throw 'Vérifier les neuf héros avant la cuisson'}
    if(!(Test-ReaperMaterialCurrent)){
        if($Step -eq 'Cook'){throw 'Matériau du Faucheur à régénérer avec Tools/Build.ps1 Editor avant cuisson'}
        & "$b\Build.bat" SillageEditor Win64 Development "$project" -WaitMutex -MaxParallelActions=8
        if($LASTEXITCODE){exit $LASTEXITCODE}
        Update-ReaperMaterial
    }
    $flags = @('-cook','-stage','-pak','-iostore','-archive',"-archivedirectory=$PWD\$Output")
    if ($Step -eq 'Cook') { $flags = @('-cook') }
    else { $flags += '-build' }
    if($IncrementalCook){$flags += '-cookincremental'}
    if($DiskCookCache){
        $store=Join-Path $PWD 'Local/CookCache'
        if($store -match '[\s"()%&|]'){throw 'Chemin incompatible avec le cache local de cuisson'}
        [void](New-Item -ItemType Directory -Force -Path $store)
        if((Get-Item -LiteralPath $store).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Utiliser un dossier physique pour le cache'}
        # Sans ZenStore, la cuisson itérative a besoin des versions de sérialisation.
        if($IncrementalCook){$flags += '-VersionCookedContent'}
        $flags += "-AdditionalCookerOptions=-SkipZenStore -DDC-NoDefaultGraph -DDC=(InstalledEnginePak,Local(DeleteUnused=false,DeprecationWarning=false)) -LocalDataCachePath=$store"
    }
    & "$b\RunUAT.bat" BuildCookRun "-project=$project" -nop4 -WaitForUATMutex '-ubtargs=-WaitMutex -MaxParallelActions=4' -unattended -utf8output -platform=Win64 -clientconfig=Shipping -nodebuginfo -map=/Engine/Maps/Entry -nocompileeditor @flags
 }
}
$status=$LASTEXITCODE
if ($status -eq 0 -and $Step -eq 'Package') {
    $win=Join-Path $PWD "$Output\Windows"
    if(!(Test-Path -LiteralPath "$win\Sillage.exe")){throw 'Lanceur Windows introuvable'}
    [void](New-Item -ItemType Directory -Path "$win\Licences" -Force)
    Copy-Item -Path 'Content\Type\*-LICENSE.txt' -Destination "$win\Licences"
    Copy-Item -LiteralPath "$PSScriptRoot\LIRE-MOI.txt" -Destination $win
}
exit $status
