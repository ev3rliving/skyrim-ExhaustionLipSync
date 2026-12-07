param([string]$Version='1.1.0')
$ErrorActionPreference='Stop'
if($Version -notmatch '^\d+\.\d+\.\d+$'){throw 'Invalid version'}
$taskRoot=$PSScriptRoot
$taskManifest=Get-Content -LiteralPath (Join-Path $taskRoot 'distribution/audio-hashes.json') -Raw | ConvertFrom-Json
if($taskManifest.Count -ne 11){throw 'Expected 11 audio hashes'}
$taskStage=Join-Path $taskRoot ('release/stage-'+$Version+'-'+[Guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path (Join-Path $taskStage 'SKSE/Plugins'),(Join-Path $taskStage 'Sound/FX/ExhaustionLipSync'),(Join-Path $taskStage 'licenses') -Force
Copy-Item -LiteralPath (Join-Path $taskRoot 'package/SKSE/Plugins/ExhaustionLipSync.dll') -Destination (Join-Path $taskStage 'SKSE/Plugins')
Copy-Item -LiteralPath (Join-Path $taskRoot 'config/ExhaustionLipSync.ini') -Destination (Join-Path $taskStage 'SKSE/Plugins')
foreach($taskEntry in $taskManifest){
 if($taskEntry.name -notmatch '^breath_[fm]_[1-6]\.wav$'){throw 'Invalid filename'}
 $taskSource=Join-Path $taskRoot ('package/Sound/FX/ExhaustionLipSync/'+$taskEntry.name)
 if((Get-FileHash -LiteralPath $taskSource).Hash -ne $taskEntry.sha256){throw "Missing/incorrect audio: $($taskEntry.name)"}
 Copy-Item -LiteralPath $taskSource -Destination (Join-Path $taskStage 'Sound/FX/ExhaustionLipSync')
}
Copy-Item -LiteralPath (Join-Path $taskRoot 'RELEASE-README.md') -Destination (Join-Path $taskStage 'README.md')
Copy-Item -LiteralPath (Join-Path $taskRoot 'CHANGELOG.md') -Destination $taskStage
Copy-Item -Path (Join-Path $taskRoot 'package/licenses/*') -Destination (Join-Path $taskStage 'licenses')
Copy-Item -LiteralPath (Join-Path $taskRoot 'distribution/licenses/Exhaustion-audio.txt') -Destination (Join-Path $taskStage 'licenses')
Copy-Item -LiteralPath (Join-Path $taskRoot 'distribution/audio-hashes.json') -Destination $taskStage
$taskZip=Join-Path $taskRoot ('release/Exhaustion-LipSync-'+$Version+'.zip')
Compress-Archive -Path (Join-Path $taskStage '*') -DestinationPath $taskZip -Force
$taskCheck=Join-Path $taskRoot ('release/verify-complete-'+$Version+'-'+[Guid]::NewGuid().ToString('N'))
Expand-Archive -LiteralPath $taskZip -DestinationPath $taskCheck
# Validate the archive itself in an empty directory. Never run setup here.
foreach($taskEntry in $taskManifest){
 $taskWav=Join-Path $taskCheck ('Sound/FX/ExhaustionLipSync/'+$taskEntry.name)
 if((Get-FileHash -LiteralPath $taskWav).Hash -ne $taskEntry.sha256){throw 'Archived audio mismatch'}
}
if((Get-FileHash -LiteralPath (Join-Path $taskCheck 'SKSE/Plugins/ExhaustionLipSync.dll')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $taskRoot 'package/SKSE/Plugins/ExhaustionLipSync.dll')).Hash){throw 'Archived DLL mismatch'}
$taskFiles=@(Get-ChildItem -LiteralPath $taskCheck -Recurse -File)
$taskExpectedCount=16+@(Get-ChildItem -LiteralPath (Join-Path $taskStage 'licenses') -File).Count
if($taskFiles.Count -ne $taskExpectedCount){throw "Unexpected archive file count: $($taskFiles.Count)"}
if($taskFiles | Where-Object {$_.Extension -in '.pex','.psc','.esp','.log','.cmd','.ps1'}){throw 'Unexpected runtime package file'}
Get-FileHash -LiteralPath $taskZip | ConvertTo-Json | Set-Content -LiteralPath ($taskZip+'.sha256.json')
Write-Output "PASS: $taskZip contains 11 verified WAVs, DLL, INI, documentation and licenses. No setup was run."
