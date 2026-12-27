param([switch]$IntegrationOnly)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$work=New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ("ThaiRPG-check-"+[guid]::NewGuid()))
$failed=@()
Push-Location $work.FullName
try {
    $cases=@(Get-ChildItem $PSScriptRoot -Filter '*-integration.c')
    foreach($case in $cases){
        Write-Host "Testing $($case.BaseName)"
        $exe=Join-Path $work.FullName ($case.BaseName+'.exe')
        clang -fms-extensions -O2 -w $case.FullName "$root/src/Overlay.cpp" -o $exe -luser32 -lgdi32 -lshell32 -lpsapi -ladvapi32 -lole32 -lwinmm -ld3d11 -ld3dcompiler -ldxgi -luuid -lstdc++
        if(!$LASTEXITCODE){& $exe}
        if($LASTEXITCODE){$failed+=$case.Name}
    }
    if(!$IntegrationOnly){
        foreach($suite in 'tests/run.ps1','tests/models.ps1','tests/maintenance.ps1','scripts/SetupGUI.ps1'){
            $opts=@()
            if($suite -like '*SetupGUI*'){$opts+='-SelfTest'}
            Write-Host "Testing $suite"
            powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$root/$suite" @opts
            if($LASTEXITCODE){$failed+=$suite}
        }
    }
    if($failed.Count){throw "Failed $failed"}
    Write-Host "PASS $($cases.Count) integration suites"
} finally { Pop-Location }
