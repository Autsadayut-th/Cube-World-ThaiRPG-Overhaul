$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Join-Path $PSScriptRoot '..\mod\models'
$manifest=Join-Path $root 'manifest.csv'
$rows=@(Import-Csv $manifest | Where-Object Group -ne village)
if($rows.Count -ne 2223){throw 'Unexpected non-village count'}
$tmp=Join-Path ([IO.Path]::GetTempPath()) ('Village-'+[guid]::NewGuid())
node "$PSScriptRoot/build-villager-concepts.cjs" "$tmp/concepts"
if($LASTEXITCODE){throw 'Village concept generation failed'}
node "$PSScriptRoot/build-village.cjs" "$tmp/concepts" "$tmp/models"
if($LASTEXITCODE){throw 'Village generation failed'}
$pack='village/life.zip'
$sha=[Security.Cryptography.SHA256]::Create()
try {
    foreach($file in (Get-ChildItem "$tmp/models" -File | Sort-Object Name)){
        if($file.Name -in $rows.Name){throw "Slot conflict $($file.Name)"}
        $hash=[BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($file.FullName))) -replace '-',''
        $rows+=[pscustomobject]@{Group='village';Pack=$pack;Name=$file.Name;SHA256=$hash}
        $file.LastWriteTime=[datetime]'2020-01-01'
    }
} finally { $sha.Dispose() }
if($rows.Count -ne 2263){throw 'Village count mismatch'}
[IO.Compression.ZipFile]::CreateFromDirectory("$tmp/models","$tmp/life.zip")
[void][IO.Directory]::CreateDirectory("$root/village")
Copy-Item "$tmp/life.zip" "$root/$pack"
Copy-Item "$tmp/VillageSlots.inc" "$PSScriptRoot/../src/lp/VillageSlots.inc"
[IO.File]::WriteAllLines($manifest, [string[]]($rows | ConvertTo-Csv -NoTypeInformation), [Text.UTF8Encoding]::new($false))
Remove-Item -LiteralPath $tmp -Recurse -Force
