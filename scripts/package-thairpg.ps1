$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Split-Path -Parent $PSScriptRoot
$release='v4.5.1.2 Model Polish'
$info=(Get-Item -LiteralPath "$root\scripts\LevelPoints\LevelPoints.dll").VersionInfo
if ($info.FileVersion -ne '4.5.1.2' -or $info.ProductVersion -ne $info.FileVersion -or !$info.FileDescription.EndsWith($release)) {
    throw "Build LevelPoints.dll for $release before packaging"
}
$zip=Join-Path $root 'dist\CubeWorld-ThaiRPG-v4.5.1.2-Model-Polish.zip'
[void][IO.Directory]::CreateDirectory((Split-Path $zip))
$stage=Join-Path ([IO.Path]::GetTempPath()) ("ThaiRPG-package-"+[guid]::NewGuid())
[void][IO.Directory]::CreateDirectory("$stage\scripts\LevelPoints")
foreach ($rel in 'Setup-ThaiRPG.bat','README-TH.md','mod','itemdata','scripts\SetupGUI.ps1','scripts\SupportTools.ps1','scripts\LevelPoints\Maintenance.ps1','scripts\ThaiModels.ps1','scripts\LevelPoints\LevelPoints.dll','scripts\LevelPoints\ThaiRPG-Swap.exe','scripts\LevelPoints\ModernControls.ps1','scripts\LevelPoints\CubeModLoader.fip') {
    Copy-Item -LiteralPath (Join-Path $root $rel) -Destination (Join-Path $stage $rel) -Recurse
}
[void][IO.Directory]::CreateDirectory("$stage\docs")
foreach ($doc in 'BUGS-v4.3.1.0-th.md','v43-effects-th.md','v43-phase34-th.md','v43-phase56-th.md','CHANGELOG-th.txt','VERSION-th.md','ui-phase1-th.md','ui-phase2-th.md','chat-guide-th.md'){
    Copy-Item -LiteralPath "$root\docs\$doc" -Destination "$stage\docs"
}
Copy-Item -LiteralPath "$root\docs\roadmap" -Destination "$stage\docs\roadmap" -Recurse
$rows=Import-Csv -LiteralPath "$stage\mod\models\manifest.csv"
if ($rows.Count -ne 2263) { throw 'Model count mismatch' }
$sha=[Security.Cryptography.SHA256]::Create()
$archives=@{}
try {
    foreach ($row in $rows) {
        $packRel=if ($row.PSObject.Properties['Pack']) { $row.Pack } else { '' }
        if ($packRel) {
            $packPath=Join-Path "$stage\mod\models" ($packRel -replace '/','\')
            if (!$archives.ContainsKey($packPath)) { $archives[$packPath]=[IO.Compression.ZipFile]::OpenRead($packPath) }
            $entry=$archives[$packPath].GetEntry($row.Name)
            if (!$entry) { throw "$packRel::$($row.Name)" }
            $s=$entry.Open()
            try { $h=([BitConverter]::ToString($sha.ComputeHash($s)) -replace '-','') } finally { $s.Dispose() }
            if ($h -ne $row.SHA256) { throw "$packRel::$($row.Name)" }
        } else {
            $file=Join-Path "$stage\mod\models" "$($row.Group)\$($row.Name)"
            if ((Get-FileHash -LiteralPath $file).Hash -ne $row.SHA256) { throw $file }
        }
    }
    $packedTotal=0
    foreach ($z in $archives.Values) { $packedTotal+=$z.Entries.Count }
    if ($archives.Count -ne 15 -or $packedTotal -ne 2263) { throw 'Packed entry count mismatch' }
} finally {
    foreach ($z in $archives.Values) { $z.Dispose() }
    $sha.Dispose()
}
if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
[IO.Compression.ZipFile]::CreateFromDirectory($stage,$zip)
Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
"$((Get-FileHash -LiteralPath $zip).Hash)  $([IO.Path]::GetFileName($zip))" | Set-Content -LiteralPath "$zip.sha256" -Encoding ASCII
Get-Item -LiteralPath $zip
