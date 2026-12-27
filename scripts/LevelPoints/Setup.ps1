param([string]$GameDir,[switch]$Uninstall,[switch]$Quiet,[switch]$CheckOnly,[switch]$Force)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Maintenance.ps1"
Add-Type -AssemblyName System.Windows.Forms
try{
    if(!$GameDir){
        $pick=[Windows.Forms.FolderBrowserDialog]::new()
        $pick.Description='เลือกโฟลเดอร์ Cube World ที่มี cubeworld.exe'
        $pick.SelectedPath=Join-Path ${env:ProgramFiles(x86)} 'Steam\steamapps\common\Cube World'
        if($pick.ShowDialog() -ne 'OK'){return}
        $GameDir=$pick.SelectedPath
    }
    if(!(Test-Path -LiteralPath (Join-Path $GameDir 'cubeworld.exe') -PathType Leaf)){throw 'ไม่พบ cubeworld.exe'}
    if(Get-Process cubeworld -ErrorAction SilentlyContinue){throw 'กรุณาปิดเกมก่อน'}
    $mods=Join-Path $GameDir 'Mods'
    $dll=Join-Path $mods 'LevelPoints.dll'
    $cfg=Join-Path $GameDir 'mods-settings.cwb'
    $loader=Join-Path $GameDir 'CubeModLoader.fip'
    $src=Join-Path $PSScriptRoot 'LevelPoints.dll'
    $setting='Mods\LevelPoints.dll:1'
    $lines=@()
    if(Test-Path -LiteralPath $cfg){
        $lines=@([IO.File]::ReadAllLines($cfg)|Where-Object {$_ -notmatch '^Mods[\\/]LevelPoints\.dll:'})
    }
    if($Uninstall){
        if($CheckOnly){return}
        $snapshot=New-ThaiBackup $GameDir
        if(Test-Path -LiteralPath $dll){
            if(!$Force -and (Get-FileHash $dll).Hash -ne (Get-FileHash $src).Hash){throw 'ไฟล์ม็อดต่างจากรุ่นที่ติดตั้ง กรุณาใช้ตัวถอนรุ่นเดียวกัน'}
            & (Join-Path $PSScriptRoot 'ModernControls.ps1') -GameDir $GameDir -Restore
            Remove-Item -LiteralPath $dll
        }
        $swapDst=Join-Path $mods 'ThaiRPG-Swap.exe'
        if(Test-Path -LiteralPath $swapDst){Remove-Item -LiteralPath $swapDst}
        if(Test-Path -LiteralPath $cfg){Copy-Item -LiteralPath $cfg -Destination ($cfg+'.bak') -Force}
        $msg='ถอน Level Points แล้ว เก็บแต้มและตัวโหลดไว้'
    }else{
        $retouch=Test-Path -LiteralPath (Join-Path $GameDir "CubeWorldRetouch.fip")
        if((Get-FileHash (Join-Path $GameDir 'cubeworld.exe')).Hash -ne 'A1EFBBD41EEB8DF08395C4D6511194D416CB70A14054B2A2000B9F5CDBCFA65B'){throw 'เกมคนละรุ่นกับที่รองรับ ไม่ได้ติดตั้งม็อด'}
        if(!(Test-Path -LiteralPath $src -PathType Leaf)){throw 'ไม่พบ LevelPoints.dll'}
        $allowedCml=@('3B0C333BF733D158211C22918FE2DFA9605BAE8EB7FE4F7363BCB6B27E59C71C','99C87AF89D1E27ED4FBC881105F4E60111FB2589549CD3097F290A297765A2AD')
        if(!$retouch -and (Test-Path -LiteralPath $loader) -and ($allowedCml -notcontains (Get-FileHash -LiteralPath $loader).Hash)){
            throw 'ThaiRPG Overhaul v4.2.1.0 Stability & Quality of Life ต้องใช้ CubeModLoader 7.3 ที่รองรับการฆ่าศัตรู พบตัวโหลดอื่นจึงคงไฟล์เดิมไว้'
        }
        if($CheckOnly){return}
        $snapshot=New-ThaiBackup $GameDir
        if(Test-Path -LiteralPath $cfg){Copy-Item -LiteralPath $cfg -Destination ($cfg+'.bak') -Force}
        if(!$retouch -and !(Test-Path -LiteralPath $loader)){Copy-Item (Join-Path $PSScriptRoot 'CubeModLoader.fip') $loader}
        [IO.Directory]::CreateDirectory($mods)|Out-Null
        Assert-ThaiGameClosed
        & (Join-Path $PSScriptRoot 'ModernControls.ps1') -GameDir $GameDir
        Assert-ThaiGameClosed
        Copy-Item $src $dll -Force
        if((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $dll).Hash){throw "DLL ไม่ตรงกับแพ็ก สำเนาเดิมอยู่ที่ $snapshot"}
        $swapSrc=Join-Path $PSScriptRoot 'ThaiRPG-Swap.exe'
        if(!(Test-Path -LiteralPath $swapSrc -PathType Leaf)){throw 'ไม่พบ ThaiRPG-Swap.exe'}
        Copy-Item $swapSrc (Join-Path $mods 'ThaiRPG-Swap.exe') -Force
        $lines+=$setting
        $msg=if($retouch){"ติดตั้ง ThaiRPG Overhaul v4.2.1.0 Stability & Quality of Life พร้อม Retouch แล้ว กด P / O เมื่อเข้าโลก"}else{"ติดตั้ง ThaiRPG Overhaul v4.2.1.0 Stability & Quality of Life แล้ว กด P / O หรือพิมพ์ /world เมื่อเข้าโลก"}
    }
    [IO.File]::WriteAllLines($cfg,[string[]]$lines,[Text.UTF8Encoding]::new($false))
    if(!$Quiet){[Windows.Forms.MessageBox]::Show($msg,'Level Points')|Out-Null}
}catch{if($Quiet){throw};[Windows.Forms.MessageBox]::Show($_.Exception.Message,'Level Points')|Out-Null}
