param([string]$GameDir)
$ErrorActionPreference='Stop'
function Set-ModsSettingsCwb([string]$gameDir, [hashtable]$modStates, [string[]]$removeMods) {
    $cwb = Join-Path $gameDir 'mods-settings.cwb'
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    $existing = New-Object System.Collections.Generic.List[string]
    $handled = @{}

    if (Test-Path -LiteralPath $cwb) {

        foreach ($raw in [System.IO.File]::ReadAllLines($cwb)) {
            $ln = $raw.Trim()
            if ($ln.Length -eq 0) { continue }
            $normKey = $null
            if ($ln -match '^(Mods[\\/][^:]+):') {
                $normKey = ($Matches[1] -replace '/', '\')
            }
            if ($normKey -and $removeMods -and ($removeMods -contains $normKey)) {
                continue
            }
            if ($normKey -and $modStates.ContainsKey($normKey)) {
                $val = if ($modStates[$normKey]) { '1' } else { '0' }
                $existing.Add("${normKey}:${val}")
                $handled[$normKey] = $true
            } else {
                $existing.Add($ln)
            }
        }
    }

    foreach ($k in $modStates.Keys) {
        if (-not $handled.ContainsKey($k)) {
            $val = if ($modStates[$k]) { '1' } else { '0' }
            $existing.Add("${k}:${val}")
        }
    }

    $content = if ($existing.Count -gt 0) { ($existing -join "`r`n") + "`r`n" } else { '' }
    [System.IO.File]::WriteAllText($cwb, $content, $utf8NoBom)
}

function Update-RetouchDictionary([string]$gameDir, [string]$backupDir, [string]$modDir, [scriptblock]$logFn) {
    $file = Join-Path $gameDir 'Mods\CubeWorldRetouch\dict_en.xml'
    if (-not (Test-Path -LiteralPath $file)) { return }
    $templatePath = Join-Path $modDir 'dict_en.xml'
    if (-not (Test-Path -LiteralPath $templatePath)) { return }

    $original = [System.IO.File]::ReadAllText($file)
    $result = $original
    $template = [System.IO.File]::ReadAllText($templatePath)
    $names = @{
        BrownAlpaca         = 'อัลปากาสีน้ำตาล'
        BlueTurtle          = 'เต่าสีน้ำเงิน'
        BrownCat            = 'แมวสีน้ำตาล'
        WhiteCat            = 'แมวสีขาว'
        GreenSlime          = 'สไลม์สีเขียว'
        PinkSlime           = 'สไลม์สีชมพู'
        YellowSlime         = 'สไลม์สีเหลือง'
        BlueSlime           = 'สไลม์สีน้ำเงิน'
        SkillWaterExplosion = 'ระเบิดวารี'
        SkillFlameTorrent   = 'กระแสเพลิง'
    }
    foreach ($id in $names.Keys) {
        $v = $names[$id]
        if (-not $id.StartsWith('Skill')) { $v = '{ #plural ' + $v + ' | ' + $v + ' }' }
        $pattern = '(<(?:name|speech) id="' + $id + '"[^>]*>\s*)[^<]+?(\s*</)'
        $result = $result -creplace $pattern, ('${1}' + $v + '${2}')
    }
    foreach ($id in 'QuicksandTrap', 'ShadowShooter', 'FlameRush', 'WaterBubbles') {
        foreach ($kind in 'description', 'details') {
            $pattern = '<speech id="' + $kind + ':Skill' + $id + '">[^<]*</speech>'
            $replacement = [regex]::Match($template, $pattern).Value
            if ($replacement) { $result = $result -creplace $pattern, $replacement.Replace('$', '$$') }
        }
    }
    if ($result -ceq $original) { return }
    [xml]$null = $result
    $save = Join-Path $backupDir 'retouch-dict_en.xml'
    if (-not (Test-Path -LiteralPath $save)) { Copy-Item -LiteralPath $file -Destination $save }
    [System.IO.File]::WriteAllText($file, $result, [System.Text.UTF8Encoding]::new($false))
    if ($logFn) { & $logFn 'อัปเดตชื่อและคำอธิบายสกิลใน Retouch แล้ว' }
}

function Install-Thai([string]$GameDir){
$g=(Get-Item -LiteralPath $GameDir).FullName
if(!(Test-Path -LiteralPath "$g\cubeworld.exe" -PathType Leaf)){throw 'ไม่พบ cubeworld.exe'}
if(Get-Process cubeworld -ErrorAction SilentlyContinue){throw 'กรุณาปิดเกมก่อนติดตั้ง'}
$data="$PSScriptRoot\Data"
$ret=Test-Path -LiteralPath "$g\CubeWorldRetouch.fip" -PathType Leaf
$cml=Test-Path -LiteralPath "$g\CubeModLoader.fip" -PathType Leaf
$mode=if($ret){'Retouch'}else{'CubeModLoader'}
Write-Host "โหมด $mode"
$files=@('dict_en.xml','resource1.dat','resource2.dat','Mods\ThaiMod.dll','Mods\ThaiMod\font.ttf','Mods\ThaiMod\ui_th.txt','Mods\ThaiMod\retouch_th.txt')
if(!$ret -and !$cml){$files+='CubeModLoader.fip'}
foreach($f in $files){if(!(Test-Path -LiteralPath "$data\$f" -PathType Leaf)){throw "Missing $f"}}
$bak="$g\ThaiBackup\$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
$targets=$files+@('mods-settings.cwb')
if($ret){$targets+='Mods\CubeWorldRetouch\dict_en.xml'}
if($ret -and $cml){$targets+='CubeModLoader.fip'}
[IO.Directory]::CreateDirectory($bak) | Out-Null
foreach($f in $targets){
    if(Test-Path -LiteralPath "$g\$f" -PathType Leaf){
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName("$bak\$f")) | Out-Null
        [IO.File]::Copy("$g\$f","$bak\$f")
    }else{Add-Content -LiteralPath "$bak\new-files.txt" -Value $f -Encoding ascii}
}
Write-Host "สำรองไว้ที่ $bak"
try{
    [IO.Directory]::CreateDirectory("$g\Mods\ThaiMod") | Out-Null
    if($ret){
        Update-RetouchDictionary $g $bak $data {param($msg) Write-Host $msg}
        if($cml){Move-Item -LiteralPath "$g\CubeModLoader.fip" -Destination "$bak\CubeModLoader.fip.disabled"}
    }
    foreach($f in $files){[IO.File]::Copy("$data\$f","$g\$f",$true)}
    Set-ModsSettingsCwb $g @{'Mods\ThaiMod.dll'=$true} @()
    Write-Host "ติดตั้งภาษาไทยสำเร็จ ($mode) เลือก English ในเกม" -ForegroundColor Green
}catch{
    $failure=$_
    foreach($f in $targets){
        if(Test-Path -LiteralPath "$bak\$f"){Copy-Item -LiteralPath "$bak\$f" -Destination "$g\$f" -Force -ErrorAction Continue}
        elseif(Test-Path -LiteralPath "$g\$f" -PathType Leaf){Remove-Item -LiteralPath "$g\$f" -ErrorAction Continue}
    }
    throw $failure
}

}
function Find-CubeWorld {
    param([string[]]$Roots)
    $libraries = @($Roots)
    foreach($root in $Roots){
        if(!$root){continue}
        $vdf = "$root\steamapps\libraryfolders.vdf"
        if([IO.File]::Exists($vdf)){
            foreach($line in (Get-Content -LiteralPath $vdf -Encoding UTF8 -ErrorAction SilentlyContinue)){
                if($line -match '^\s*"path"\s+"([^"]+)"'){
                    $libraries += $Matches[1].Replace('\\','\')
                }
            }
        }
    }
    foreach($lib in ($libraries | Where-Object {$_} | Select-Object -Unique)){
        $folder = "$lib\steamapps\common\Cube World"
        if([IO.File]::Exists("$folder\cubeworld.exe")){return $folder}
    }
}

function Show-ThaiInstaller {
    Add-Type -AssemblyName System.Windows.Forms,System.Drawing
    [Windows.Forms.Application]::EnableVisualStyles()
    $form = New-Object Windows.Forms.Form
    $form.Icon = [Drawing.Icon]::new("$PSScriptRoot\ThaiCube.ico",32,32)
    $form.Text = 'Cube World ภาษาไทย'
    $form.Font = New-Object Drawing.Font('Tahoma',11)
    $form.AutoScaleMode = 'Dpi'
    $form.ClientSize = New-Object Drawing.Size(590,330)
    $form.StartPosition = 'CenterScreen'
    $form.FormBorderStyle = 'FixedDialog'
    $form.MaximizeBox = $false
    $form.BackColor = 'White'
    function Add-Control($type,$caption,$x,$y,$w,$h){
        $control = New-Object "Windows.Forms.$type"
        $control.SetBounds($x,$y,$w,$h)
        $control.Text = $caption
        $form.Controls.Add($control)
        return $control
    }
    $heading = Add-Control Label 'ติดตั้งภาษาไทยให้ Cube World' 24 18 550 42
    $heading.Font = New-Object Drawing.Font('Tahoma',17,[Drawing.FontStyle]::Bold)
    $status = Add-Control Label '' 26 72 540 30
    $path = Add-Control TextBox '' 26 107 399 32
    $path.ReadOnly = $true
    $browse = Add-Control Button 'เลือกไฟล์เกม…' 435 102 129 37
    $help = Add-Control Label '' 26 156 540 75
    $install = Add-Control Button 'ติดตั้งภาษาไทย' 26 249 538 54
    $install.FlatStyle = 'Flat'
    $install.BackColor = '#006958'
    $install.ForeColor = 'White'
    $install.Font = New-Object Drawing.Font('Tahoma',13,[Drawing.FontStyle]::Bold)
    $refresh = {
        $install.Enabled = [IO.File]::Exists("$($path.Text)\cubeworld.exe") -and $path.Text.Length -gt 0
        if($install.Enabled){
            $mode = if([IO.File]::Exists("$($path.Text)\CubeWorldRetouch.fip")){'Retouch'}else{'เกมปกติ'}
            $status.Text = "พบเกมแล้ว ($mode)  กรุณาปิดเกมก่อนติดตั้ง"
            $help.Text = "ตรวจสอบตำแหน่งเกมด้านบน แล้วกดติดตั้งภาษาไทย`r`nตัวติดตั้งจะสำรองไฟล์เดิมไว้ใน ThaiBackup ในโฟลเดอร์เกม"
        }else{
            $status.Text = 'ยังไม่พบเกม  กด «เลือกไฟล์เกม» แล้วเลือก cubeworld.exe'
            $help.Text = "หาตำแหน่งเกมได้ในคลัง Steam โดยคลิกขวาที่ Cube World`r`nเลือก จัดการ > เรียกดูไฟล์ภายในเครื่อง แล้วคัดลอกที่อยู่`r`nไปวางในช่องชื่อไฟล์ของหน้าต่างเลือกไฟล์เกม"
        }
    }
    $roots = @((Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath,
        (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam' -ErrorAction SilentlyContinue).InstallPath,
        "${env:ProgramFiles(x86)}\Steam")
    $path.Text = Find-CubeWorld $roots
    & $refresh
    $browse.Add_Click({
        $picker = New-Object Windows.Forms.OpenFileDialog
        $picker.Title = 'เลือก cubeworld.exe ในโฟลเดอร์เกม'
        $picker.Filter = 'Cube World|cubeworld.exe'
        if($picker.ShowDialog($form) -eq 'OK'){
            $path.Text = [IO.Path]::GetDirectoryName($picker.FileName)
            & $refresh
        }
        $picker.Dispose()
    })
    $install.Add_Click({
        if($install.Tag -eq 'done'){$form.Close();return}
        $browse.Enabled = $install.Enabled = $false
        $install.Text = 'กำลังสำรองไฟล์และติดตั้ง…'
        $form.Refresh()
        try{
            Install-Thai $path.Text
            $heading.Text = 'ติดตั้งภาษาไทยสำเร็จ'
            $status.Text = 'เปิด Cube World ผ่าน Steam ได้เลย'
            $help.Text = "ในเกมให้เลือกภาษา English เพื่อแสดงข้อความภาษาไทย`r`nหากติดตั้งหรืออัปเดต Retouch ภายหลัง ให้เปิดตัวติดตั้งนี้อีกครั้ง"
            $install.Tag = 'done'
            $install.Text = 'เสร็จสิ้น'
        }catch{
            [void][Windows.Forms.MessageBox]::Show($form,$_.Exception.Message,'ติดตั้งไม่สำเร็จ','OK','Warning')
            $browse.Enabled = $true
            $install.Text = 'ลองติดตั้งอีกครั้ง'
        }
        $install.Enabled = $true
    })
    [void]$form.ShowDialog()
    $form.Dispose()
}
if($GameDir){Install-Thai $GameDir}else{Show-ThaiInstaller}


