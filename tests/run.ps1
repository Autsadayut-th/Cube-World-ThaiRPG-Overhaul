$ErrorActionPreference='Stop'
$dir=Join-Path ([IO.Path]::GetTempPath()) ("ThaiRPG-tests-"+[guid]::NewGuid())
New-Item -ItemType Directory $dir | Out-Null
foreach($t in Get-ChildItem $PSScriptRoot -Filter 'test*.c'){
    $exe=Join-Path $dir ($t.BaseName+'.exe')
    clang -DSPRINT_FAKE_CLOCK -O2 $t.FullName -o $exe
    if($LASTEXITCODE){throw $t.Name}
    & $exe
    if($LASTEXITCODE){throw $t.Name}
}
