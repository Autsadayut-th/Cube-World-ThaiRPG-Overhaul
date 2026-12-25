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
            $status.Text = 'ยังไม่พบเกม  กด “เลือกไฟล์เกม” แล้วเลือก cubeworld.exe'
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
