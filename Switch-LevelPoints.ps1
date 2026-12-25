param([switch]$Restore,[switch]$Quiet)
$ErrorActionPreference='Stop'
$game='C:\Program Files (x86)\Steam\steamapps\common\Cube World'
$root=Join-Path $PSScriptRoot 'backup\levelpoints-trial'
$pkg=Join-Path $root 'LevelPoints'
$rt=Join-Path $game 'CubeWorldRetouch.fip'
$off=$rt+'.disabled'
$loader=Join-Path $game 'CubeModLoader.fip'
$dll=Join-Path $game 'Mods\LevelPoints.dll'
$cfg=Join-Path $game 'mods-settings.cwb'
try{
    if(Get-Process -Name cubeworld -ErrorAction SilentlyContinue){throw 'กรุณาเซฟและปิด Cube World ก่อน'}
    if((Get-FileHash (Join-Path $game 'cubeworld.exe')).Hash -ne 'A1EFBBD41EEB8DF08395C4D6511194D416CB70A14054B2A2000B9F5CDBCFA65B'){throw 'เกมคนละเวอร์ชัน'}
    if($Restore){
        if(!(Test-Path -LiteralPath $off) -or (Test-Path -LiteralPath $rt)){throw 'ไม่พบ Retouch ที่พักไว้ หรือเปิดใช้อยู่แล้ว'}
        if((Get-FileHash $loader).Hash -ne (Get-FileHash "$pkg\CubeModLoader.fip").Hash){throw 'ตัวโหลดเกมเปลี่ยนไปแล้ว'}
        & "$pkg\Setup.ps1" -GameDir $game -Quiet -Uninstall
        Move-Item -LiteralPath $loader -Destination (Join-Path $root ('loader-'+[DateTime]::Now.Ticks+'.bak'))
        Rename-Item -LiteralPath $off -NewName 'CubeWorldRetouch.fip'
        $msg='เปิดใช้งาน Retouch กลับแล้ว เก็บแต้ม Level Points ไว้ตามเดิม'
    }else{
        if(!(Test-Path -LiteralPath $rt) -or (Test-Path -LiteralPath $off) -or (Test-Path -LiteralPath $loader) -or (Test-Path -LiteralPath $dll)){throw 'ชุดม็อดไม่ตรงกับชุด Retouch เดิม กรุณาตรวจสอบก่อนสลับ'}
        $snapshot=Join-Path $root ('before-'+[DateTime]::Now.Ticks)
        New-Item -ItemType Directory -Path $snapshot|Out-Null
        Copy-Item -LiteralPath "$game\Save","$game\Mods\CubeWorldRetouch",$rt,$cfg -Destination $snapshot -Recurse
        foreach($item in Get-ChildItem "$game\Save" -Recurse -File){
            if((Get-FileHash -LiteralPath $item.FullName).Hash -ne (Get-FileHash -LiteralPath $item.FullName.Replace($game,$snapshot)).Hash){throw 'สำรองเซฟไม่ครบ'}
        }
        if(Get-Process -Name cubeworld -ErrorAction SilentlyContinue){throw 'เกมเปิดอยู่'}
        Rename-Item -LiteralPath $rt -NewName 'CubeWorldRetouch.fip.disabled'
        try{
            & "$pkg\Setup.ps1" -GameDir $game -Quiet
            if((Get-FileHash $dll).Hash -ne (Get-FileHash "$pkg\LevelPoints.dll").Hash -or (Get-FileHash $loader).Hash -ne (Get-FileHash "$pkg\CubeModLoader.fip").Hash -or !((Get-Content $cfg) -contains 'Mods\LevelPoints.dll:1')){throw 'ตรวจสอบการติดตั้งไม่ผ่าน'}
        }catch{
            if(!(Get-Process cubeworld -ErrorAction SilentlyContinue)){
                if(Test-Path $loader){Move-Item -LiteralPath $loader -Destination "$snapshot\loader.bak"}
                if(Test-Path $dll){Move-Item -LiteralPath $dll -Destination "$snapshot\points.bak"}
                Copy-Item "$snapshot\mods-settings.cwb" $cfg -Force
                Rename-Item -LiteralPath $off -NewName 'CubeWorldRetouch.fip'
            }
            throw
        }
        $msg='ติดตั้ง Level Points แล้ว เปิดเกมหลัก เข้าโลก แล้วกด F8'
    }
    if($Quiet){Write-Output $msg}else{Add-Type -AssemblyName System.Windows.Forms;[Windows.Forms.MessageBox]::Show($msg,'Cube World')|Out-Null}
}catch{if($Quiet){throw};Add-Type -AssemblyName System.Windows.Forms;[Windows.Forms.MessageBox]::Show($_.Exception.Message,'Cube World')|Out-Null}
