$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$models=Join-Path $PSScriptRoot '..\mod\models'
$manifest=Join-Path $models 'manifest.csv'
$rows=@(Import-Csv $manifest | Where-Object {$_.Pack -notlike '*/astral.zip'})
if($rows.Count -ne 2095){throw 'Unexpected base model count'}
$tmp=Join-Path ([IO.Path]::GetTempPath()) ('Astral-'+[guid]::NewGuid())
node "$PSScriptRoot/build-expansion.cjs" $tmp
if($LASTEXITCODE){throw 'Mesh generation failed'}
foreach($group in 'weapons','creatures'){
    $pack="$group/astral.zip"
    $entries=Get-ChildItem "$tmp/$group" -File | Sort-Object Name
    foreach($entry in $entries){
        if($entry.Name -in $rows.Name){throw $entry.Name}
        $rows+=[pscustomobject]@{Group=$group;Pack=$pack;Name=$entry.Name;SHA256=(Get-FileHash $entry.FullName).Hash}
    }
    [IO.Compression.ZipFile]::CreateFromDirectory("$tmp/$group","$tmp/$group.zip")
}
if($rows.Count -ne 2263){throw 'Expansion count mismatch'}
foreach($group in 'weapons','creatures'){Copy-Item "$tmp/$group.zip" "$models/$group/astral.zip"}
$rows | Export-Csv $manifest -NoTypeInformation -Encoding utf8
