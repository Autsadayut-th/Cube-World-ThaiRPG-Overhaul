param([Parameter(Mandatory=$true)][string]$GameDir,[switch]$Restore)
$ErrorActionPreference='Stop'
$cfg=Join-Path $GameDir 'controls.cfg'
$ini=Join-Path $GameDir 'Mods\LevelPoints.ini'
$backup=Join-Path $GameDir 'Mods\ModernControlsBackup'
if(Test-Path -LiteralPath (Join-Path $GameDir 'CubeWorldRetouch.fip')){return}
if(Get-Process cubeworld -ErrorAction SilentlyContinue){throw 'กรุณาปิด Cube World ก่อนเปลี่ยนปุ่ม'}
if($Restore){
    if(Test-Path "$backup\controls.cfg"){
        if(Test-Path $cfg){Copy-Item $cfg "$backup\controls-last.cfg" -Force}
        Copy-Item "$backup\controls.cfg" $cfg -Force
    }
    return
}
[void][IO.Directory]::CreateDirectory($backup)
if((Test-Path $cfg) -and !(Test-Path "$backup\controls.cfg")){Copy-Item $cfg "$backup\controls.cfg"}
if((Test-Path $ini) -and !(Test-Path "$backup\LevelPoints.ini")){Copy-Item $ini "$backup\LevelPoints.ini"}
$layout=@'
ButtonAttack 0 1
ButtonSpecialAttack 1 1
ButtonQuickItem 2 0
ButtonUp 17 0
ButtonDown 31 0
ButtonLeft 30 0
ButtonRight 32 0
ButtonJump 57 0
ButtonDodge 29 0
ButtonUse 18 0
ButtonLamp 33 0
ButtonUltimateSkill 19 0
ButtonClassSkill 16 0
ButtonWalk 35 0
ButtonCallPet 20 0
ButtonWorldMap 50 0
ButtonRingMenu 15 0
ButtonInventory 48 0
ButtonMultiplayerMenu 36 0
ButtonCraftingMenu 47 0
ButtonSystemMenu 37 0
ButtonZoomIn 0 0
ButtonZoomOut 0 0
'@
$keys=$layout -split '\r?\n'
if(Test-Path $cfg){
    $extra=[IO.File]::ReadAllLines($cfg) | Where-Object {$_ -and !(($keys -replace ' .*','') -contains ($_ -replace ' .*',''))}
    if($extra){$keys+=$extra}
}
[IO.File]::WriteAllLines($cfg,[string[]]$keys,[Text.Encoding]::ASCII)
if(Test-Path $ini){
    $enc=[Text.Encoding]::GetEncoding(28591)
    $text=$enc.GetString([IO.File]::ReadAllBytes($ini))
    if($text -notmatch '(?im)^ModernLayout=41\s*$' -and $text -match '(?im)^\[Controls\]\r?$'){
        $text=$text -replace '(?im)^Mouse4=Q(?=\r?$)','Mouse4=1' -replace '(?im)^Mouse5=NONE(?=\r?$)','Mouse5=DASH'
        $text=$text -replace '(?im)^\[Controls\](?=\r?$)',"[Controls]`r`nModernLayout=41"
        [IO.File]::WriteAllBytes($ini,$enc.GetBytes($text))
    }
}
