param([string]$Archive='Livraison\Sillage-1.10.0-Portable-Win64.zip')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$dest="$PWD\Local\Essai portable $([guid]::NewGuid().ToString('N'))"
[IO.Compression.ZipFile]::ExtractToDirectory((Resolve-Path $Archive).Path,$dest)
$root="$dest\Windows"
if(Test-Path -LiteralPath "$root\Redist"){throw 'Redist inattendu'}
$bin="$root\Sillage\Binaries\Win64"
$launch=Start-Process -FilePath "$root\Sillage.exe" -WorkingDirectory $dest -WindowStyle Hidden -ArgumentList '-SkyTest -CoopTest=98 -windowed -ForceRes -ResX=768 -ResY=432 -nosound -nosplash -unattended -corelimit=2' -PassThru
$loaded=@{}
for($i=0;$i -lt 150 -and !$launch.HasExited;$i++){
    Start-Sleep -Milliseconds 120
    foreach($game in Get-Process -Name Sillage-Win64-Shipping -ErrorAction SilentlyContinue){
        if($game.Path -ne "$bin\Sillage-Win64-Shipping.exe"){continue}
        foreach($mod in $game.Modules){
            if($mod.ModuleName -match '^(msvcp140|vcruntime140)'){
                if($mod.FileName -ne "$bin\$($mod.ModuleName)"){throw "Runtime externe $($mod.FileName)"}
                $loaded[$mod.ModuleName]=$true
            }
        }
    }
    if($loaded.Count -ge 3){break}
}
if(!$launch.WaitForExit(30000) -or $launch.ExitCode){throw 'Échec du lancement'}
foreach($name in 'msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll'){
    if(!$loaded[$name]){throw "DLL locale non observée $name"}
    Write-Host "PASS app-local $name"
}
& pwsh -NoProfile -File QA/Windows.ps1 -Root $root -Test Verify
if($LASTEXITCODE){throw 'Solo'}
foreach($mode in 'Epic','2'){
    & pwsh -NoProfile -File QA/Coop.ps1 -Root $root -Mode $mode
    if($LASTEXITCODE){throw "Coop $mode"}
}
Write-Host 'PASS portable'
