param([string]$Log="C:\Program Files (x86)\Steam\steamapps\common\Cube World\Mods\LevelPoints.log")
$lines=Get-Content -LiteralPath $Log -Encoding UTF8
$mark=$lines | Select-String -SimpleMatch 'wild breeds build = ' | Select-Object -Last 1
if(!$mark){throw 'No Wild Breeds session in this log'}
$session=$lines | Select-Object -Skip $mark.LineNumber
$names='คอลลี่ลมเหนือ','เต่าแกนเพลิง','แมวเงาจันทร์','หมาป่ากะโหลก','ยักษ์ตาอำพัน','โกเลมเหมันต์'
foreach($id in 0..5){
    [pscustomobject]@{
        Breed=$names[$id]
        SpawnPair=[bool]($session -match "wild pair created id = $id$")
        Alive=[bool]($session -match "wild living breed id = $id$")
        WithBase=[bool]($session -match "wild coexist living id = $id$")
        Pet=if($id -lt 3){[bool]($session -match "wild tagged pet id = $id$")}else{'-'}
    }
}
