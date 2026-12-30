$ErrorActionPreference='Stop'
. "$PSScriptRoot\..\scripts\ThaiModels.ps1"
$game=Join-Path ([IO.Path]::GetTempPath()) ("ThaiModels-"+[guid]::NewGuid())
$dir=[IO.Directory]::CreateDirectory("$game\sprites").FullName
$rows=Import-Csv "$PSScriptRoot\..\mod\models\manifest.csv"
$sample=Join-Path $dir $rows[0].Name
[IO.File]::WriteAllText($sample,'before')
$legacy='weapons','creatures','wild-breeds'
$all=$legacy+'weapons-extra'+'armor'+'armor-extra'+'village'+'characters'+'adventure'+'jewelry'+'items'
$armor=Join-Path $dir 'iron-chest1.cub'
[IO.File]::WriteAllText($armor,'original armor')
if ((Sync-ThaiModels $game @('weapons')) -ne 485) {throw 'partial'}
if ((Sync-ThaiModels $game $legacy) -ne 725) {throw 'legacy'}
if ([IO.File]::ReadAllText($armor) -ne 'original armor') {throw 'unselected armor'}
if ((Sync-ThaiModels $game @('armor')) -ne 400) {throw 'armor only'}
$collision=Join-Path $dir 'web-hand1.cub'
[IO.File]::WriteAllText($collision,'another mod')
try { Sync-ThaiModels $game @('village'); throw 'village conflict missed' }
catch { if (!$_.Exception.Message.Contains($collision)) {throw} }
if ([IO.File]::ReadAllText($collision) -ne 'another mod' -or (Test-Path "$dir/fiber-hand2.cub")) {throw 'village overwrite'}
[IO.File]::Delete($collision)
if ((Sync-ThaiModels $game @('village')) -ne 40) {throw 'village only'}
$portrait=Join-Path $dir 'human-head-m01.cub'
[IO.File]::WriteAllText($portrait,'other character mod')
try { Sync-ThaiModels $game @('characters'); throw 'portrait conflict missed' }
catch { if (!$_.Exception.Message.Contains($portrait)) {throw} }
if ([IO.File]::ReadAllText($portrait) -ne 'other character mod' -or (Test-Path "$dir/orc-hair-m08.cub")) {throw 'portrait overwrite'}
[IO.File]::Delete($portrait)
if ((Sync-ThaiModels $game @('characters')) -ne 185) {throw 'characters only'}
$adv=Join-Path $dir 'glider.cub'
[IO.File]::WriteAllText($adv,'other adventure mod')
try { Sync-ThaiModels $game @('adventure'); throw 'adventure conflict missed' }
catch { if (!$_.Exception.Message.Contains($adv)) {throw} }
if ([IO.File]::ReadAllText($adv) -ne 'other adventure mod' -or (Test-Path "$dir/campfire.cub")) {throw 'adventure overwrite'}
[IO.File]::Delete($adv)
if ((Sync-ThaiModels $game @('adventure')) -ne 33) {throw 'adventure only'}
$aex=Join-Path $dir 'steel-chest1.cub'
[IO.File]::WriteAllText($aex,'other armor extra mod')
try { Sync-ThaiModels $game @('armor-extra'); throw 'armor-extra conflict missed' }
catch { if (!$_.Exception.Message.Contains($aex)) {throw} }
if ([IO.File]::ReadAllText($aex) -ne 'other armor extra mod' -or (Test-Path "$dir/obsidian-helmet.cub")) {throw 'armor-extra overwrite'}
[IO.File]::Delete($aex)
if ((Sync-ThaiModels $game @('armor-extra')) -ne 201) {throw 'armor-extra only'}
$wex=Join-Path $dir 'obsidian-sword.cub'
[IO.File]::WriteAllText($wex,'other weapon extra mod')
try { Sync-ThaiModels $game @('weapons-extra'); throw 'weapons-extra conflict missed' }
catch { if (!$_.Exception.Message.Contains($wex)) {throw} }
if ([IO.File]::ReadAllText($wex) -ne 'other weapon extra mod' -or (Test-Path "$dir/pitchfork.cub")) {throw 'weapons-extra overwrite'}
[IO.File]::Delete($wex)
if ((Sync-ThaiModels $game @('weapons-extra')) -ne 426) {throw 'weapons-extra only'}
$jew=Join-Path $dir 'gold-ring1-random1.cub'
[IO.File]::WriteAllText($jew,'other jewelry mod')
try { Sync-ThaiModels $game @('jewelry'); throw 'jewelry conflict missed' }
catch { if (!$_.Exception.Message.Contains($jew)) {throw} }
if ([IO.File]::ReadAllText($jew) -ne 'other jewelry mod' -or (Test-Path "$dir/silver-amulet5-random5.cub")) {throw 'jewelry overwrite'}
[IO.File]::Delete($jew)
if ((Sync-ThaiModels $game @('jewelry')) -ne 102) {throw 'jewelry only'}
$itm=Join-Path $dir 'life-flask.cub'
[IO.File]::WriteAllText($itm,'other item mod')
try { Sync-ThaiModels $game @('items'); throw 'items conflict missed' }
catch { if (!$_.Exception.Message.Contains($itm)) {throw} }
if ([IO.File]::ReadAllText($itm) -ne 'other item mod' -or (Test-Path "$dir/bomb1.cub")) {throw 'items overwrite'}
[IO.File]::Delete($itm)
if ((Sync-ThaiModels $game @('items')) -ne 151) {throw 'items only'}
$wild=Join-Path $dir 'spike-chest1.cub'
if ((Get-ModelHash $wild) -ne ($rows | Where-Object Name -eq 'spike-chest1.cub').SHA256) {throw 'wild changed'}
if ((Sync-ThaiModels $game $all) -ne 2263) {throw 'update'}
if ((Sync-ThaiModels $game $all) -ne 2263) {throw 'repeat'}
if (Get-Command node -ErrorAction SilentlyContinue) {
    node "$PSScriptRoot/model-geometry.cjs" $dir
    if ($LASTEXITCODE) { throw 'model geometry' }
    node "$PSScriptRoot/character-models.cjs" $dir
    if ($LASTEXITCODE) { throw 'character geometry' }
} else { Write-Warning 'Node.js unavailable, skipped CUB geometry check' }
[IO.File]::WriteAllText($sample,'other')
try { Sync-ThaiModels $game -Restore; throw 'conflict missed' }
catch { if (!$_.Exception.Message.Contains($sample)) {throw} }
if ([IO.File]::ReadAllText($sample) -ne 'other') {throw 'overwrite'}
[IO.File]::Delete($sample)
if ((Sync-ThaiModels $game -Restore) -ne 2263) {throw 'restore'}
if ([IO.File]::ReadAllText($armor) -ne 'original armor') {throw 'armor restore'}
[IO.File]::Delete($armor)
if ((Get-ChildItem $dir -File | Measure-Object).Count -ne 1 -or [IO.File]::ReadAllText($sample) -ne 'before') {throw 'original'}
if ((Sync-ThaiModels $game -Restore) -ne 0) {throw 'repeat restore'}
[IO.File]::Delete($sample)
[IO.Directory]::Delete($dir)
[IO.Directory]::Delete("$game\Mods")
[IO.Directory]::Delete($game)
'PASS partial, update, reinstall, conflicts, restore and cleanup'
