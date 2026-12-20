param([ValidateSet('Editor','Bake','Ship','Play','Cook','Package','QA')][string]$Step='Editor',
    [string]$UE='C:\Program Files\Epic Games\UE_5.9',[string]$ArgsGame='',[string]$Output='Livraison')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$project = (Resolve-Path Sillage.uproject).Path
$b = Join-Path $UE 'Engine\Build\BatchFiles'
$editor = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor.exe'
$cmd = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
switch ($Step) {
 Editor { & "$b\Build.bat" SillageEditor Win64 Development "$project" -WaitMutex -MaxParallelActions=8 }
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
    $flags = @('-cook','-stage','-pak','-iostore','-archive',"-archivedirectory=$PWD\$Output")
    if ($Step -eq 'Cook') { $flags = @('-cook') }
    else { $flags += '-build' }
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
