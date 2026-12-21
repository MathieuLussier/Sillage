# Editor studies only. Keep them out of Windows evidence and user saves.
function New-SillageEditorStudy {
    param([Parameter(Mandatory)][string]$ProjectRoot,
          [Parameter(Mandatory)][string]$Study,
          [Parameter(Mandatory)][string]$ProfileRoot)
    $folder=(Resolve-Path -LiteralPath $ProjectRoot).Path
    $project=(Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
    if($PSVersionTable.PSVersion.Major -lt 7 -or $folder -ne $project -or
       $env:SILLAGE_QA_LOCAL -ne '1'){throw 'Utiliser PowerShell 7, -Root . et SILLAGE_QA_LOCAL=1 pour une étude en éditeur.'}
    $profilePath=(Resolve-Path -LiteralPath $ProfileRoot).Path
    $local=(Resolve-Path -LiteralPath "$project/Local").Path
    if(!$profilePath.StartsWith($local+'\',[StringComparison]::OrdinalIgnoreCase) -or
       (Test-Path -LiteralPath "$profilePath/Saved") -or (Test-Path -LiteralPath "$profilePath/Build.json")){
        throw 'Une étude en éditeur exige un dossier local neuf.'
    }
    $manifest=Get-Content -LiteralPath "$project/Binaries/Win64/UnrealEditor.modules" -Raw|ConvertFrom-Json
    if(!$manifest.BuildId -or $manifest.Modules.Sillage -ne 'UnrealEditor-Sillage.dll'){throw 'Module de jeu introuvable.'}
    $file=(Get-Item -LiteralPath "$project/Binaries/Win64/UnrealEditor-Sillage.dll").FullName
    $sha=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
    $exe=(Get-Item -LiteralPath 'F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe').FullName
    $uproject=(Get-Item -LiteralPath "$project/Sillage.uproject").FullName
    [ordered]@{editor=$true; study=$Study; module=$manifest.Modules.Sillage; engine=$manifest.BuildId; sha256=$sha} |
        ConvertTo-Json | Set-Content -LiteralPath "$profilePath/Build.json" -Encoding utf8NoBOM
    Write-Host "Unreal Editor $($manifest.BuildId) · $sha · $profilePath"
    [pscustomobject]@{Launcher=$exe; Module=$file; Hash=$sha; Prefix='"'+$uproject+'" -game -ArcPreview '}
}
function Assert-SillageEditorStudy {
    param([Parameter(Mandatory)]$Study)
    if((Get-FileHash -LiteralPath $Study.Module -Algorithm SHA256).Hash -ne $Study.Hash){
        throw 'Changement de module pendant la prise.'
    }
}

# Profiling begins after the cold engine launch. Isolated studies have no
# asset discovery cache. In the longest measured start, indexing alone took
# 127.76 s. Keep the fixture, frame and network deadlines unchanged.
function Wait-SillageEditorStartup {
    param([Parameter(Mandatory)][System.Diagnostics.Process]$Child,
          [Parameter(Mandatory)][string]$EngineLog)
    if($env:SILLAGE_QA_LOCAL -ne '1' -or
       !([IO.Path]::GetFullPath($EngineLog).StartsWith(
         [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../Local'))+'\',[StringComparison]::OrdinalIgnoreCase))){
        throw 'Journal de démarrage réservé aux études locales.'
    }
    $watch=[Diagnostics.Stopwatch]::StartNew()
    $checkedBytes=0L
    while(!$Child.HasExited -and $watch.Elapsed.TotalSeconds -lt 300){
        if([IO.File]::Exists($EngineLog)){
            $stream=$null
            try{
                $stream=[IO.FileStream]::new($EngineLog,[IO.FileMode]::Open,[IO.FileAccess]::Read,
                        ([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
                if($stream.Length -gt $checkedBytes){
                    # Retain an overlap in case the line spans two flushes.
                    $stream.Position=[math]::Max(0L,$checkedBytes-256L)
                    $reader=[IO.StreamReader]::new($stream,[Text.Encoding]::UTF8,$true)
                    try{
                        $part=$reader.ReadToEnd()
                        $checkedBytes=$stream.Position
                    }finally{$reader.Dispose()}
                    if($part -match 'LogLoad: \(Engine Initialization\) Total time: ([0-9.]+) seconds'){
                        Write-Host "UE initialisé en $($Matches[1]) s · PID $($Child.Id)"
                        return
                    }
                }
            }catch [IO.IOException]{
                if($Child.HasExited){break}
            }finally{if($stream){$stream.Dispose()}}
        }
        if($Child.WaitForExit(250)){break}
    }
    # On early exit the caller still verifies the process and all results.
    # A missing marker grants no unbounded extension to a stuck child.
    if(!$Child.HasExited){Write-Warning "Initialisation UE non observée, délai du banc actif · PID $($Child.Id)"}
}
