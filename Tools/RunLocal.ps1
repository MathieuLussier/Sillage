param([string]$Task='Editor',[string]$Extra='',[string]$Name=$Task)
Set-Location (Split-Path $PSScriptRoot -Parent)
[void](New-Item -Type Directory -Path Local -Force)
$proc = Start-Process -FilePath 'pwsh.exe' -ArgumentList "-NoProfile -File Tools\Build.ps1 -Step $Task $Extra" -WindowStyle Hidden -RedirectStandardOutput "$PWD\Local\$Name.log" -RedirectStandardError "$PWD\Local\$Name.err" -PassThru
$proc.Id
