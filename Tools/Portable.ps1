param([Parameter(Mandatory)][string]$Windows,[Parameter(Mandatory)][string]$Version)
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $source=(Resolve-Path -LiteralPath $Windows).Path
    $zip="$PWD\Livraison\Sillage-$Version-Portable-Win64.zip"
    if(Test-Path -LiteralPath $zip){throw "Archive existante $zip"}
    $work="Local\Portable-$([guid]::NewGuid().ToString('N'))"
    $win="$work\Windows"
    [void](New-Item -ItemType Directory -Path $win)
    $vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs=& $vswhere -version '[17.0,18.0)' -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw "Visual Studio 2022 C++ absent"}
    $crt=Get-ChildItem -Path "$vs\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT" -Directory |
        Where-Object {$_.Parent.Parent.Name -match '^14\.\d+\.\d+$'} |
        Sort-Object {[version]$_.Parent.Parent.Name} -Descending | Select-Object -First 1
    if(!$crt -or [version]$crt.Parent.Parent.Name -lt [version]'14.44.0'){throw 'Runtime x64 v143 14.44 ou supérieur requis'}
    $tools=Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
    cmd.exe /d /c "call `"$tools`" > nul && rc /nologo /fo $work\icon.res Tools\PortableLauncher.rc && cl /nologo /std:c++20 /utf-8 /O2 /MT /EHsc /W4 /WX /Fo:$work\ /Fe:$win\Sillage.exe Tools\PortableLauncher.cpp $work\icon.res user32.lib /link /SUBSYSTEM:WINDOWS /DYNAMICBASE /NXCOMPAT"
    if($LASTEXITCODE){throw 'Compilation du lanceur impossible'}
    foreach($folder in 'Sillage','Engine','Licences'){
        Copy-Item -LiteralPath "$source\$folder" -Destination $win -Recurse
    }
    foreach($file in 'NOTICES.txt','Manifest_NonUFSFiles_Win64.txt','Manifest_UFSFiles_Win64.txt'){
        Copy-Item -LiteralPath "$source\$file" -Destination $win
    }
    Copy-Item -LiteralPath Tools\COOP.txt,Tools\LIRE-MOI.txt -Destination $win
    $actual=(Get-Item -LiteralPath "$win\Sillage.exe").VersionInfo.ProductVersion
    if($actual -ne $Version){throw "Version du lanceur $actual, archive $Version"}
    foreach($guide in 'COOP.txt','LIRE-MOI.txt'){
        $header=Get-Content -LiteralPath "$win\$guide" -First 1
        if(!$header -or !$header.StartsWith("SILLAGE $Version ",[StringComparison]::Ordinal)){throw "Version différente dans $guide"}
    }
    $bin="$win\Sillage\Binaries\Win64"
    foreach($name in 'Sillage-Win64-Shipping.exe','SillageEOS.ini'){
        if(!(Test-Path -LiteralPath "$bin\$name")){throw "Absent $name"}
    }
    foreach($dll in Get-ChildItem -LiteralPath $crt.FullName -Filter '*.dll'){
        $sig=Get-AuthenticodeSignature -LiteralPath $dll.FullName
        if($sig.Status -ne 'Valid' -or $sig.SignerCertificate.Subject -notmatch '(^|, )O=Microsoft Corporation(,|$)'){throw "Signature invalide $dll"}
        Copy-Item -LiteralPath $dll.FullName -Destination $bin
    }
    foreach($dll in 'msvcp140.dll','msvcp140_1.dll','vcruntime140.dll','vcruntime140_1.dll'){
        if(!(Test-Path -LiteralPath "$bin\$dll")){throw "Absent $dll"}
    }
    if(Get-ChildItem $win -File -Recurse | Where-Object {$_.Extension -in '.sav','.log','.pdb','.msi' -or $_.Name -in 'Room.txt','Peer.txt','Name.txt','vc_redist.x64.exe'}){throw 'Données inattendues dans le paquet'}
    [IO.Compression.ZipFile]::CreateFromDirectory((Resolve-Path $win).Path,$zip,[IO.Compression.CompressionLevel]::Fastest,$true)
    Get-FileHash -LiteralPath $zip | Format-List
}finally{Pop-Location}
