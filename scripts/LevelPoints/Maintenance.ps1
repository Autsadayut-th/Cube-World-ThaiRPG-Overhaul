# Shared by both installers. Never use a path read from a manifest as a destination.
function Assert-ThaiGameClosed {
    if(Get-Process -Name cubeworld -ErrorAction SilentlyContinue){throw 'กรุณาปิดเกม Cube World ก่อน'}
}
function Assert-ThaiPath($path){
    if((Test-Path -LiteralPath $path) -and ((Get-Item -LiteralPath $path -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){
        throw "ไม่รองรับลิงก์ในชุดสำรอง $path"
    }
}
function Get-ThaiTree($dir){
    Assert-ThaiPath $dir
    if(Test-Path -LiteralPath $dir){
        foreach($entry in Get-ChildItem -LiteralPath $dir -Force -ErrorAction Stop){
            if($entry.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "พบลิงก์ $entry"}
            if($entry.PSIsContainer){Get-ThaiTree $entry.FullName}else{$entry.FullName}
        }
    }
}
function Get-ThaiCorePaths {
    'controls.cfg','mods-settings.cwb','CubeModLoader.fip','CubeWorldRetouch.fip','CubeWorldRetouch.fip.disabled',
    'Mods\CubeWorldRetouch\dict_en.xml','Mods\LevelPoints.ini','Mods\LevelPoints.dll','Mods\ThaiRPG-Swap.exe','Mods\ThaiMod.dll','Mods\ItemDetails.dll',
    'Mods\ThaiMod\font.ttf','Mods\ThaiMod\ui_th.txt','Mods\ThaiMod\retouch_th.txt','Mods\ItemDetails\items-th.tsv',
    'dict_en.xml','logo.bmp','resource1.dat','resource2.dat'
}
function Get-ThaiSnapshotFiles($base){
    foreach($dir in '','Mods','Mods\CubeWorldRetouch','Mods\ThaiMod','Mods\ItemDetails'){Assert-ThaiPath "$base\$dir"}
    foreach($rel in Get-ThaiCorePaths){
        $p="$base\$rel"
        Assert-ThaiPath $p
        if(Test-Path -LiteralPath $p -PathType Leaf){$rel}
    }
    foreach($p in Get-ThaiTree "$base\Save"){$p.Substring($base.Length+1)}
}
function Get-ThaiVersion($base){
    $path="$base\Mods\LevelPoints.dll"
    if(Test-Path -LiteralPath $path -PathType Leaf){
        $v=(Get-Item -LiteralPath $path).VersionInfo.FileVersion
        if($v){return $v}
        return 'ไม่ทราบรุ่น'
    }
    'ยังไม่ติดตั้ง'
}
function Get-ThaiBackupRoot($base){
    if(!(Test-Path -LiteralPath "$base\cubeworld.exe" -PathType Leaf)){throw 'กรุณาเลือกโฟลเดอร์เกม'}
    Assert-ThaiPath "$base\ThaiRPG-Backups"
    "$base\ThaiRPG-Backups"
}
function Test-ThaiBackup($folder){
    Assert-ThaiPath $folder
    if(!(Test-Path -LiteralPath "$folder\data" -PathType Container) -or
       (Get-FileHash -LiteralPath "$folder\files.csv").Hash -ne (Get-Content -LiteralPath "$folder\files.sha256" -Raw).Trim()){throw 'รายการสำรองเสียหาย'}
    $rows=@(Import-Csv -LiteralPath "$folder\files.csv" -ErrorAction Stop)
    $files=@(Get-ThaiSnapshotFiles "$folder\data")
    $index=@{}
    foreach($r in $rows){$index.Add($r.Path,$r.SHA256)}
    if($index.Count -ne $files.Count){throw 'ไฟล์สำรองไม่ครบ'}
    foreach($rel in $files){
        if($index[$rel] -ne (Get-FileHash -LiteralPath "$folder\data\$rel" -ErrorAction Stop).Hash){throw "สำเนาเสียหาย $rel"}
    }
}
function New-ThaiBackup([string]$GameDir){
    $ErrorActionPreference='Stop'
    Assert-ThaiGameClosed
    $base=(Get-Item -LiteralPath $GameDir).FullName.TrimEnd('\')
    $root=Get-ThaiBackupRoot $base
    $id=(Get-Date -Format 'yyyyMMdd-HHmmss')+'-'+[guid]::NewGuid().ToString('N').Substring(0,8)
    $folder="$root\$id"
    [void][IO.Directory]::CreateDirectory("$folder\data")
    $files=@(Get-ThaiSnapshotFiles $base)
    $rows=foreach($rel in $files){
        $target="$folder\data\$rel"
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
        [IO.File]::Copy("$base\$rel",$target)
        [pscustomobject]@{Path=$rel;SHA256=(Get-FileHash -LiteralPath "$base\$rel").Hash}
    }
    if($files.Count){$rows|Export-Csv -LiteralPath "$folder\files.csv" -NoTypeInformation -Encoding UTF8}
    else{Set-Content -LiteralPath "$folder\files.csv" -Value 'Path,SHA256' -Encoding ASCII}
    (Get-FileHash -LiteralPath "$folder\files.csv").Hash | Set-Content -LiteralPath "$folder\files.sha256" -Encoding ASCII
    Test-ThaiBackup $folder
    $after=@(Get-ThaiSnapshotFiles $base)
    if($files.Count -ne $after.Count -or ($files.Count -and (Compare-Object $files $after))){throw 'รายการไฟล์เปลี่ยนระหว่างสำรอง'}
    Assert-ThaiGameClosed
    Set-Content -LiteralPath "$folder\version.txt" -Value (Get-ThaiVersion $base) -Encoding UTF8
    $folder
}
function Restore-ThaiBackup([string]$GameDir,[string]$Id,[switch]$IncludeSave){
    $ErrorActionPreference='Stop'
    Assert-ThaiGameClosed
    if($Id -notmatch '^\d{8}-\d{6}-[0-9a-f]{8}$'){throw 'รหัสสำรองไม่ถูกต้อง'}
    $base=(Get-Item -LiteralPath $GameDir).FullName.TrimEnd('\')
    $root=Get-ThaiBackupRoot $base
    $folder="$root\$Id"
    if(!(Test-Path -LiteralPath "$folder\version.txt")){throw 'ชุดสำรองยังไม่สมบูรณ์'}
    Test-ThaiBackup $folder
    if($IncludeSave -and !(Test-Path -LiteralPath "$folder\data\Save")){throw 'ชุดนี้ไม่มีเซฟ'}
    $safety=New-ThaiBackup $base
    $park="$safety\previous"
    Assert-ThaiGameClosed
    $changed=@()
    try{
        $paths=@(Get-ThaiCorePaths)
        if($IncludeSave){$paths+='Save'}
        foreach($rel in $paths){
            if($rel -eq 'Mods\LevelPoints.dll' -or $rel -eq 'Save'){Assert-ThaiGameClosed}
            $src="$folder\data\$rel"
            $dst="$base\$rel"
            if(!(Test-Path -LiteralPath $src) -and !(Test-Path -LiteralPath $dst)){continue}
            if($rel -ne 'Save' -and (Test-Path -LiteralPath $dst -PathType Container)){throw "พบโฟลเดอร์แทนไฟล์ $rel"}
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName("$park\$rel"))
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))
            if(Test-Path -LiteralPath $dst){Move-Item -LiteralPath $dst -Destination "$park\$rel"}
            $changed+=$rel
            if(Test-Path -LiteralPath $src){Copy-Item -LiteralPath $src -Destination $dst -Recurse -Force}
        }
        foreach($r in Import-Csv -LiteralPath "$folder\files.csv"){
            if(!$IncludeSave -and $r.Path.StartsWith('Save\')){continue}
            if((Get-FileHash -LiteralPath "$base\$($r.Path)").Hash -ne $r.SHA256){throw "กู้คืนไม่ครบ $($r.Path)"}
        }
    }catch{
        foreach($rel in $changed){
            $dst="$base\$rel"
            if(Test-Path -LiteralPath $dst){Move-Item -LiteralPath $dst -Destination "$dst.failed-$Id"}
            if(Test-Path -LiteralPath "$park\$rel"){Move-Item -LiteralPath "$park\$rel" -Destination $dst}
        }
        throw
    }
    $safety
}
