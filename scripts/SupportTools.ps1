$script:ReleaseSite='https://github.com/Autsadayut-th/Cube-World-ThaiRPG-Overhaul/releases'
function Get-ThaiReleaseStatus($tag,$installed,$package){
    if($tag -notmatch '^v(\d+\.\d+\.\d+\.\d+)$'){throw 'อ่านเลขรุ่นจาก GitHub ไม่ได้'}
    $latest=[version]$Matches[1]
    $current=if($installed -match '^\d+\.\d+\.\d+\.\d+$'){[version]$installed}else{[version]$package}
    if($latest -gt $current){return "มีรุ่นใหม่ $tag"}
    if($latest -eq $current){return "ตรงกับรุ่นล่าสุด $tag"}
    "รุ่นที่ใช้ใหม่กว่ารุ่นเผยแพร่ $tag"
}
function Get-ThaiRelease {
    $uri='https://api.github.com/repos/Autsadayut-th/Cube-World-ThaiRPG-Overhaul/releases/latest'
    $result=Invoke-RestMethod -Uri $uri -UserAgent 'ThaiRPG-Setup' -TimeoutSec 10 -ErrorAction Stop
    $result.tag_name
}
function Test-ThaiInstallation($base,$root){
    $ErrorActionPreference='Stop'
    $map=@{
        'scripts\LevelPoints\LevelPoints.dll'='Mods\LevelPoints.dll'
        'scripts\LevelPoints\ThaiRPG-Swap.exe'='Mods\ThaiRPG-Swap.exe'
        'mod\Mods\ThaiMod.dll'='Mods\ThaiMod.dll'
        'mod\Mods\ThaiMod\ui_th.txt'='Mods\ThaiMod\ui_th.txt'
        'mod\fonts\ChakraPetch-Bold.ttf'='Mods\ThaiMod\font.ttf'
        'mod\logo.bmp'='logo.bmp'
        'scripts\LevelPoints\CubeModLoader.fip'='CubeModLoader.fip'
        'mod\dict_en.xml'='dict_en.xml'
        'mod\Mods\ItemDetails.dll'='Mods\ItemDetails.dll'
        'itemdata\items-th.tsv'='Mods\ItemDetails\items-th.tsv'
    }
    $fontIssues=''
    if(Test-Path -LiteralPath "$base\Mods\ThaiMod.dll"){
        foreach($resource in 'resource1.dat','resource2.dat'){
            if((Get-ModelHash "$base\$resource") -ne (Get-ModelHash "$root\mod\fonts\ChakraPetch-Bold.ttf")){$fontIssues+=" $resource"}
        }
    }
    $checked=0
    $issues=@()
    if($fontIssues){$issues+="ตรวจฟอนต์$fontIssues"}
    if(Test-Path -LiteralPath "$base\Mods\ThaiMod.dll"){$checked+=2}
    foreach($key in $map.Keys){
        $rel=$map[$key]
        $package=Get-ModelHash "$root\$key"
        if($package -eq 'absent'){ $issues+="แพ็กขาด $key";continue }
        $group=if($key -like 'scripts*'){'LevelPoints'}elseif($key -like 'itemdata*' -or $key -like '*ItemDetails*'){'ItemDetails'}else{'ThaiMod'}
        if(!(Test-Path -LiteralPath "$base\Mods\$group.dll") -and !(Test-Path -LiteralPath "$base\$rel")){
            if($rel -eq "Mods\$group.dll"){$issues+="ไม่พบหรือไม่ได้เลือกติดตั้ง $rel"}
            continue
        }
        if($rel -eq 'CubeModLoader.fip' -and (Test-Path -LiteralPath "$base\CubeWorldRetouch.fip")){continue}
        if($rel -in @('dict_en.xml','logo.bmp') -and !(Test-Path -LiteralPath "$base\Mods\ThaiMod.dll")){continue}
        $checked++
        if((Get-ModelHash "$base\$rel") -ne $package){$issues+="ขาดหรือต่างจากแพ็ก $rel"}
    }
    $state="$base\Mods\ThaiRPG_Models\installed.csv"
    if(Test-Path -LiteralPath $state){
        $rows=@(Import-Csv -LiteralPath $state)
        $known=@{}
        foreach($r in Import-Csv -LiteralPath "$root\mod\models\manifest.csv"){$known[$r.Name]=$r.SHA256}
        $legacy=0
        $seen=@{}
        foreach($r in $rows){
            if($r.Name -notmatch '^[a-z0-9_-]+\.cub$' -or $r.Installed -notmatch '^[0-9a-f]{64}$' -or $seen.ContainsKey($r.Name)){throw 'รายการโมเดลไม่ถูกต้อง'}
            $seen[$r.Name]=$true
            $checked++
            $expected=$known[$r.Name]
            if(!$expected){$legacy++;$expected=$r.Installed}
            if((Get-ModelHash "$base\sprites\$($r.Name)") -ne $expected){$issues+="ตรวจโมเดล $($r.Name)"}
        }
        $current=$rows.Count-$legacy
        if($current -ne $known.Count){$issues+="จำนวนโมเดลในแพ็กที่ลง $current จาก $($known.Count)"}
        "โมเดลปัจจุบัน $current ไฟล์ • ตรวจเพิ่มจากทะเบียนรุ่นก่อน $legacy ไฟล์"
    }else{$issues+='ไม่พบทะเบียนโมเดล หรือไม่ได้เลือกติดตั้งโมเดล'}
    "ตรวจ SHA-256 รวม $checked ไฟล์ พบข้อสังเกต $($issues.Count) รายการ"
    $issues
}
function Export-ThaiReport($base,$dest){
    $ErrorActionPreference='Stop'
    $temp=Join-Path ([IO.Path]::GetTempPath()) ("ThaiRPG-report-"+[guid]::NewGuid())
    [void][IO.Directory]::CreateDirectory($temp)
    try {
        "ThaiRPG $(Get-ThaiVersion $base)" | Set-Content -LiteralPath "$temp\version.txt" -Encoding UTF8
        foreach($rel in 'Mods\LevelPoints.log','Mods\ThaiMod\thai_log.txt'){
            $p="$base\$rel"
            if(!(Test-Path -LiteralPath $p -PathType Leaf)){continue}
            $name=[IO.Path]::GetFileName($p)
            Get-Content -LiteralPath $p -Tail 600 -Encoding UTF8 | ForEach-Object {
                if($_ -notmatch '(?i)chat|player name|character name|password|token'){
                    $_ -replace '(?i)[a-z]:[\\/].*','[path]' -replace '(?i)[\w.+-]+@[\w.-]+','[email]'
                }
            } | Set-Content -LiteralPath "$temp\$name" -Encoding UTF8
        }
        [IO.Compression.ZipFile]::CreateFromDirectory($temp,$dest)
    }finally{
        foreach($name in 'version.txt','LevelPoints.log','thai_log.txt'){[IO.File]::Delete("$temp\$name")}
        [IO.Directory]::Delete($temp)
    }
}
function Get-ThaiPerfSummary($base){
    $p="$base\Mods\LevelPoints.log"
    $samples=@(if(Test-Path -LiteralPath $p){
        foreach($line in Get-Content -LiteralPath $p -Tail 5000){
            if($line -match 'perf fps=([\d.]+) workingMiB=(\d+) privateMiB=(\d+) panel=(\d+)'){
                [pscustomobject]@{FPS=[double]::Parse($Matches[1],[Globalization.CultureInfo]::InvariantCulture);RAM=[int]$Matches[2];Private=[int]$Matches[3];Panel=[int]$Matches[4]}
            }
        }
    })
    if(!$samples.Count){return 'ยังไม่มีผลวัด เปิดการวัดก่อนเริ่มเกม แล้วเข้าโลกอย่างน้อย 5 วินาที'}
    $fps=$samples|Measure-Object FPS -Minimum -Average -Maximum
    "ผลวัด $($samples.Count) ช่วงจาก LevelPoints.log (เฉลี่ยช่วงละ 5 วินาที)"
    "FPS เฉลี่ย $([math]::Round($fps.Average,1))   ต่ำสุด $($fps.Minimum)   สูงสุด $($fps.Maximum)"
    "RAM สูงสุด $(($samples|Measure-Object RAM -Maximum).Maximum) MiB   Private สูงสุด $(($samples|Measure-Object Private -Maximum).Maximum) MiB"
    $samples|Select-Object -Last 15|ForEach-Object {"$($_.FPS) FPS    RAM $($_.RAM) MiB    Private $($_.Private) MiB    เมนู $($_.Panel)"}
}

function Show-ThaiTools([string]$base){
    $win=[Windows.Forms.Form]::new()
    $win.Text='ThaiRPG  •  ดูแลเกมและตรวจสอบรุ่น'
    $win.ClientSize=[Drawing.Size]::new(740,528)
    $win.StartPosition='CenterParent'
    $win.FormBorderStyle='FixedDialog'
    $win.MaximizeBox=$false
    $win.BackColor=$C_BG
    $null=Caption $win 'ดูแลเกมและตรวจสอบรุ่น' 20 10 400 38 21 $C_MINT Bold
    $installed=if($base){Get-ThaiVersion $base}else{'ยังไม่ได้เลือกเกม'}
    $package=(Get-Item -LiteralPath "$script:LpDir\LevelPoints.dll").VersionInfo.FileVersion
    $null=Caption $win "ในเกม $installed    •    แพ็ก $package" 388 14 332 30 13 $C_GOLD Bold 'MiddleRight'
    $buttons=foreach($name in 'ตรวจรุ่น GitHub','ประวัติอัปเดต','ตรวจไฟล์ม็อด','บันทึก ZIP รายงาน','สำรองตอนนี้','กู้คืนรุ่นที่เลือก','เปิด / ปิดการวัด','ผล FPS และ RAM'){
        ActionButton $win $name 0 0 168 38 '243752' '334D70' 'FFFFFF' 14
    }
    for($i=0;$i -lt 8;$i++){$buttons[$i].SetBounds(20+177*($i%4),56+46*[math]::Floor($i/4),168,38)}
    $list=New-DarkCombo $win 20 154 452 32
    $save=New-DarkCheck $win 'ย้อนเซฟและโลกด้วย' 492 154 222 30 14 $C_GOLD Bold
    $save.Checked=$false
    $output=Place $win ([Windows.Forms.TextBox]::new()) 20 200 700 308
    $output.Multiline=$true
    $output.ReadOnly=$true
    $output.ScrollBars='Vertical'
    $output.BackColor=$C_INPUT
    $output.ForeColor=$C_TEXT
    $output.Font=UiFont 14
    function Refresh-ThaiHistory {
        $list.Items.Clear()
        $buttons[5].Enabled=$false
        if(!$base -or !(Test-Path -LiteralPath "$base\cubeworld.exe")){return}
        $root=Get-ThaiBackupRoot $base
        if(Test-Path -LiteralPath $root){
            foreach($dir in Get-ChildItem -LiteralPath $root -Directory | Sort-Object Name -Descending){
                if($dir.Name -match '^\d{8}-\d{6}-[0-9a-f]{8}$' -and (Test-Path -LiteralPath "$($dir.FullName)\version.txt")){
                    [void]$list.Items.Add("$($dir.Name)    •    $(Get-Content -LiteralPath "$($dir.FullName)\version.txt" -First 1)")
                }
            }
        }
        if($list.Items.Count){$list.SelectedIndex=0;$buttons[5].Enabled=$true}
    }
    Refresh-ThaiHistory
    if(!$list.Items.Count){[void]$list.Items.Add('ยังไม่มีชุดสำรอง');$list.SelectedIndex=0}
    $output.Lines=@('สำรองไฟล์อัตโนมัติก่อนอัปเดตและก่อนกู้คืน เก็บแยกรอบใน ThaiRPG-Backups',
        'กู้คืนไฟล์ม็อด ตัวโหลด ทรัพยากรภาษาไทย INI และปุ่มควบคุม ไม่รวมแพ็กโมเดล',
        'เลือกย้อนเซฟเฉพาะเมื่อต้องการแทนที่ตัวละครและโลกทั้งหมดด้วยชุดที่เลือก','',
        'การวัด FPS และหน่วยความจำจะเริ่มเมื่อเปิดเกมครั้งถัดไป เก็บผลทุก 5 วินาที',
        'รายงาน ZIP เก็บเฉพาะรุ่นและข้อความท้าย Log โปรดตรวจเนื้อหาก่อนนำไปแชร์')
    foreach($button in $buttons){
        $button.Add_Click({
            param($sender,$eventArgs)
            try{
                $win.UseWaitCursor=$true
                $action=[array]::IndexOf($buttons,$sender)
                if($action -gt 1 -and (!$base -or !(Test-Path -LiteralPath "$base\cubeworld.exe"))){throw 'เลือกโฟลเดอร์เกมในแท็บแรกก่อน'}
                if($action -in 2,4){$output.Text='กำลังตรวจไฟล์ กรุณารอสักครู่';$output.Refresh()}
                $marker="$base\Mods\ThaiRPG.performance"
                switch($action){
                    0 {
                        $tag=Get-ThaiRelease
                        $output.Text=Get-ThaiReleaseStatus $tag $installed $package
                        if([Windows.Forms.MessageBox]::Show($win,"$($output.Text)  เปิดหน้า Releases หรือไม่?",'GitHub','YesNo') -eq 'Yes'){
                            Start-Process "$script:ReleaseSite/latest"
                        }
                    }
                    1 {$output.Lines=[IO.File]::ReadAllLines("$script:ModRoot\docs\CHANGELOG-th.txt")}
                    2 {$output.Lines=@(Test-ThaiInstallation $base $script:ModRoot)}
                    3 {
                        $dlg=[Windows.Forms.SaveFileDialog]::new()
                        $dlg.Filter='รายงาน ZIP|*.zip'
                        $dlg.FileName="ThaiRPG-Report-$(Get-Date -Format yyyyMMdd-HHmmss).zip"
                        if($dlg.ShowDialog($win) -eq 'OK'){
                            Export-ThaiReport $base $dlg.FileName
                            $output.Text="บันทึกแล้ว $($dlg.FileName) กรุณาตรวจข้อความก่อนแชร์ ไม่มีการส่งออกอัตโนมัติ"
                        }
                        $dlg.Dispose()
                    }
                    4 {$path=New-ThaiBackup $base; Refresh-ThaiHistory; $output.Text="สำรองและตรวจ SHA-256 แล้ว $path"}
                    5 {
                        $id=$list.Text.Split(' ')[0]
                        $scope=if($save.Checked){'รวมการแทนที่เซฟตัวละครและโลกทั้งหมด'}else{'เก็บเซฟปัจจุบันไว้'}
                        if([Windows.Forms.MessageBox]::Show($win,"กู้คืนม็อดและ INI จาก $id โดย$scope ความคืบหน้าใน INI เช่น ระดับและสัญญา จะย้อนตามชุดที่เลือก ยืนยันหรือไม่?",'ตรวจสอบก่อนกู้คืน','YesNo','Warning','Button2') -eq 'Yes'){
                            $path=Restore-ThaiBackup $base $id -IncludeSave:$save.Checked
                            Update-Status
                            [void][Windows.Forms.MessageBox]::Show($win,"กู้คืนแล้ว สำเนาก่อนกู้คืนอยู่ที่ $path",'ThaiRPG')
                            $win.Close()
                        }
                    }
                    6 {
                        Assert-ThaiGameClosed
                        if(!(Test-Path -LiteralPath "$base\Mods\LevelPoints.dll")){throw 'ติดตั้ง ThaiRPG ก่อนเปิดการวัด'}
                        Assert-ThaiPath $marker
                        if(Test-Path -LiteralPath $marker){[IO.File]::Delete($marker);$output.Text='ปิดการวัดแล้ว'}
                        else{[IO.File]::WriteAllText($marker,'1');$output.Text='เปิดการวัดแล้ว เข้าเกมและเล่นอย่างน้อย 5 วินาที จากนั้นกดผล FPS และ RAM'}
                    }
                    7 {$output.Lines=@(Get-ThaiPerfSummary $base)}
                }
            }catch{$output.Text="ดำเนินการไม่สำเร็จ  $($_.Exception.Message)"}
            finally{$win.UseWaitCursor=$false}
        })
    }
    if($CaptureDir){
        $win.Add_Shown({
            try{
                $buttons[1].PerformClick()
                $bmp=[Drawing.Bitmap]::new($win.Width,$win.Height)
                $win.DrawToBitmap($bmp,[Drawing.Rectangle]::new(0,0,$win.Width,$win.Height))
                $bmp.Save("$CaptureDir\tools.png",[Drawing.Imaging.ImageFormat]::Png)
                $bmp.Dispose()
            }finally{$win.Close()}
        })
    }
    try{[void]$win.ShowDialog($form)}finally{$win.Dispose()}
}
