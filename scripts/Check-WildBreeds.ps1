param([string]$Log="C:\Program Files (x86)\Steam\steamapps\common\Cube World\Mods\LevelPoints.log")
$lines=Get-Content -LiteralPath $Log -Encoding UTF8
$mark=$lines | Select-String -SimpleMatch 'wild breeds build = ' | Select-Object -Last 1
if(!$mark){throw 'No Wild Breeds session in this log'}
$session=$lines | Select-Object -Skip $mark.LineNumber
$names='คอลลี่ลมเหนือ','เต่าแกนเพลิง','แมวเงาจันทร์','หมาป่ากะโหลก','ยักษ์ตาอำพัน','โกเลมเหมันต์','ลูกหมาป่ากะโหลก','แมวตาอำพัน','เต่าแกนเหมันต์'
foreach($id in 0..8){
    $tame = ($id -lt 3 -or $id -ge 6)
    [pscustomobject]@{
        Id=$id
        Breed=$names[$id]
        SpawnPair=[bool]($session -match "wild pair created id = $id$")
        Alive=[bool]($session -match "wild living breed id = $id$")
        WithBase=[bool]($session -match "wild coexist living id = $id$")
        Pet=if($tame){[bool]($session -match "wild tagged pet id = $id$")}else{'-'}
    }
}
Write-Output "---PET & CRASH SUMMARY---"
$session | Select-String -Pattern 'wild native slots|pet switch race|pet identity hash|pet reins|wild pet |moon cat |crash ' | ForEach-Object { $_.Line }
