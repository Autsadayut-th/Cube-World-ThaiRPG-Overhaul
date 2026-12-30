$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Join-Path $PSScriptRoot '..\mod\models'
$manifest=Join-Path $root 'manifest.csv'
$rows=@(Import-Csv $manifest | Where-Object Group -ne 'items')
if($rows.Count -ne 2112){throw 'Unexpected non-items count'}
$tmp=Join-Path ([IO.Path]::GetTempPath()) ('Items-'+[guid]::NewGuid())
node "$PSScriptRoot/build-item-models.cjs" "$tmp/models"
if($LASTEXITCODE){throw 'Items generation failed'}
$pack='items/remastered.zip'
$sha=[Security.Cryptography.SHA256]::Create()
try {
    foreach($file in (Get-ChildItem "$tmp/models" -File | Sort-Object Name)){
        if($file.Name -in $rows.Name){throw "Slot conflict $($file.Name)"}
        $hash=[BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($file.FullName))) -replace '-',''
        $rows+=[pscustomobject]@{Group='items';Pack=$pack;Name=$file.Name;SHA256=$hash}
        $file.LastWriteTime=[datetime]'2020-01-01'
    }
} finally { $sha.Dispose() }
if($rows.Count -ne 2263){throw 'Items count mismatch'}
[IO.Compression.ZipFile]::CreateFromDirectory("$tmp/models","$tmp/remastered.zip")
[void][IO.Directory]::CreateDirectory("$root/items")
Copy-Item "$tmp/remastered.zip" "$root/$pack"
[IO.File]::WriteAllLines($manifest, [string[]]($rows | ConvertTo-Csv -NoTypeInformation), [Text.UTF8Encoding]::new($false))
Remove-Item -LiteralPath $tmp -Recurse -Force
