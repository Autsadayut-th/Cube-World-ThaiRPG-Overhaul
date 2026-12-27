$ErrorActionPreference='Stop'
. "$PSScriptRoot\..\scripts\ThaiModels.ps1"
$game=Join-Path ([IO.Path]::GetTempPath()) ("ThaiModels-"+[guid]::NewGuid())
$dir=[IO.Directory]::CreateDirectory("$game\sprites").FullName
$rows=Import-Csv "$PSScriptRoot\..\mod\models\manifest.csv"
$sample=Join-Path $dir $rows[0].Name
[IO.File]::WriteAllText($sample,'before')
$all='weapons','creatures','wild-breeds'
if ((Sync-ThaiModels $game @('weapons')) -ne 485) {throw 'partial'}
if ((Sync-ThaiModels $game $all) -ne 725) {throw 'update'}
if ((Sync-ThaiModels $game $all) -ne 725) {throw 'repeat'}
[IO.File]::WriteAllText($sample,'other')
try { Sync-ThaiModels $game -Restore; throw 'conflict missed' }
catch { if (!$_.Exception.Message.Contains($sample)) {throw} }
if ([IO.File]::ReadAllText($sample) -ne 'other') {throw 'overwrite'}
[IO.File]::Delete($sample)
if ((Sync-ThaiModels $game -Restore) -ne 725) {throw 'restore'}
if ((Get-ChildItem $dir -File | Measure-Object).Count -ne 1 -or [IO.File]::ReadAllText($sample) -ne 'before') {throw 'original'}
if ((Sync-ThaiModels $game -Restore) -ne 0) {throw 'repeat restore'}
[IO.File]::Delete($sample)
[IO.Directory]::Delete($dir)
[IO.Directory]::Delete("$game\Mods")
[IO.Directory]::Delete($game)
'PASS partial, update, reinstall, conflicts, restore and cleanup'
