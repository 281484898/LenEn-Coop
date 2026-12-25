# Windows PowerShell 5.1+ / PowerShell 7, Zig 0.13.0
param(
 [Parameter(Mandatory=$true)][ValidateRange(1,4)][int]$Part,
 [Parameter(Mandatory=$true)][string]$OutputDirectory,
 [string]$Zig='zig'
)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$id='Le0'+$Part
$src=if($Part -eq 1){"$root\src"}else{"$root\$id\src"}
$zigPath=(Get-Command $Zig -CommandType Application -ErrorAction Stop).Source
$cc="$env:WINDIR/Microsoft.NET/Framework/v4.0.30319/csc.exe"
$zip=Get-Item -Path "$root/$id-Coop-*.zip"
if(@($zip).Count -ne 1 -or !(Test-Path -LiteralPath $cc)){throw 'Check the release ZIP and .NET Framework compiler.'}
if(Test-Path -LiteralPath $OutputDirectory){throw 'Use a new output directory.'}
$out=(New-Item -ItemType Directory -Path $OutputDirectory).FullName
$dist="$out\package"
Expand-Archive -LiteralPath $zip.FullName -DestinationPath $dist
$mod="$dist\LenCoop0$Part"
$launcher=Get-ChildItem -LiteralPath $dist -Filter '*.exe' -File
if(@($launcher).Count -ne 1){throw 'Expected a single launcher.'}
Push-Location -LiteralPath $src
try{
 & $zigPath cc -target x86-windows-gnu -O2 -s -shared "$id.c" -o "$out\LeCoop.dll" -lgdi32
 if($LASTEXITCODE){throw 'C compilation failed.'}
 $opts=@('/nologo','/target:winexe','/platform:x86','/codepage:65001','/optimize+')
 & $cc @opts "/out:$out\Start.exe" "/r:$mod\Steamworks.dll" Room.cs Painting.cs Launch.cs Build.cs Link.cs Session.cs "$root\controls\Controls.cs"
 if($LASTEXITCODE){throw 'Menu compilation failed.'}
 & $cc @opts "/out:$out\$($launcher.Name)" Entry.cs
 if($LASTEXITCODE){throw 'Launcher compilation failed.'}
 Copy-Item -LiteralPath "$out\LeCoop.dll","$out\Start.exe" -Destination $mod -Force
 Copy-Item -LiteralPath "$out\$($launcher.Name)" -Destination $dist -Force
}finally{Pop-Location}
Write-Output $dist
