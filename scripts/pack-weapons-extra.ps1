$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Join-Path $PSScriptRoot '..\mod\models'
$manifest=Join-Path $root 'manifest.csv'
$rows=@(Import-Csv $manifest | Where-Object Group -ne 'weapons-extra')
if($rows.Count -ne 1837){throw 'Unexpected non-weapons-extra count'}
$tmp=Join-Path ([IO.Path]::GetTempPath()) ('WeaponsExtra-'+[guid]::NewGuid())
node "$PSScriptRoot/build-weapons-extra.cjs" "$tmp/models"
if($LASTEXITCODE){throw 'Weapons Extra generation failed'}
$pack='weapons/extra.zip'
$sha=[Security.Cryptography.SHA256]::Create()
try {
    foreach($file in (Get-ChildItem "$tmp/models" -File | Sort-Object Name)){
        if($file.Name -in $rows.Name){throw "Slot conflict $($file.Name)"}
        $hash=[BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($file.FullName))) -replace '-',''
        $rows+=[pscustomobject]@{Group='weapons-extra';Pack=$pack;Name=$file.Name;SHA256=$hash}
        $file.LastWriteTime=[datetime]'2020-01-01'
    }
} finally { $sha.Dispose() }
if($rows.Count -ne 2263){throw 'Weapons Extra count mismatch'}
[IO.Compression.ZipFile]::CreateFromDirectory("$tmp/models","$tmp/extra.zip")
[void][IO.Directory]::CreateDirectory("$root/weapons")
Copy-Item "$tmp/extra.zip" "$root/$pack"
[IO.File]::WriteAllLines($manifest, [string[]]($rows | ConvertTo-Csv -NoTypeInformation), [Text.UTF8Encoding]::new($false))
Remove-Item -LiteralPath $tmp -Recurse -Force
