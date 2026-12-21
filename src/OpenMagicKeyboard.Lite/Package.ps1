$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$exe='bin\OpenMagicLite.exe'
$hash=(Get-FileHash $exe -Algorithm SHA256).Hash
$stage='bin\OpenMagicLite'
if(Test-Path $stage){throw 'Use a clean bin directory for packaging.'}
New-Item -ItemType Directory -Path $stage | Out-Null
Copy-Item $exe,package\Install.cmd,package\Uninstall.cmd $stage
Copy-Item ..\..\LICENSE "$stage\LICENSE.txt"
Copy-Item README.md "$stage\README.txt"
(Get-Content -Raw -Encoding UTF8 package\Setup.ps1).Replace('@BINARY_HASH@',$hash).TrimEnd() | Set-Content "$stage\Setup.ps1" -Encoding UTF8
if($PSVersionTable.PSVersion.Major -ge 6){
 $file=Join-Path (Resolve-Path $stage) 'Setup.ps1'
 $code=[IO.File]::ReadAllText($file)
 [IO.File]::WriteAllText($file,$code,[Text.UTF8Encoding]::new($true))
}
& "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "$stage\Setup.ps1" -Action Check
if($LASTEXITCODE){throw 'Package self-check failed'}
$dest='bin\OpenMagicLite-0.1.0-preview.1-win-x64.zip'
Compress-Archive -Path $stage -DestinationPath $dest -CompressionLevel Optimal
Get-FileHash $dest
