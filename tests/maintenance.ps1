$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
. "$root\scripts\LevelPoints\Maintenance.ps1"
. "$root\scripts\ThaiModels.ps1"
. "$root\scripts\SupportTools.ps1"
function Confirm-Result($value,$label){if(!$value){throw $label}}
$g=Join-Path ([IO.Path]::GetTempPath()) ("ThaiRPG-maint-"+[guid]::NewGuid())
[void][IO.Directory]::CreateDirectory($g)
[IO.File]::WriteAllText("$g\cubeworld.exe",'fake')
$empty=New-ThaiBackup $g
[void][IO.Directory]::CreateDirectory("$g\Save\ThaiRPG_Worlds")
[void][IO.Directory]::CreateDirectory("$g\Mods")
foreach($name in 'Save\characters.db','Save\ThaiRPG_Worlds\world.db','Mods\LevelPoints.dll','Mods\LevelPoints.ini','controls.cfg'){
    [IO.File]::WriteAllText("$g\$name",'first')
}
$first=New-ThaiBackup $g
$locked=New-ThaiBackup $g
[IO.File]::WriteAllText("$locked\files.csv",'Path,SHA256')
$blocked=$false
try{Restore-ThaiBackup $g (Split-Path $locked -Leaf)}catch{$blocked=$true}
Confirm-Result $blocked 'reject truncated manifest'
foreach($name in 'Save\characters.db','Mods\LevelPoints.dll','Mods\LevelPoints.ini'){
    [IO.File]::WriteAllText("$g\$name",'second')
}
$second=New-ThaiBackup $g
Confirm-Result ($first -ne $second) 'unique'
$safe=Restore-ThaiBackup $g (Split-Path $first -Leaf)
Confirm-Result ((Get-Content "$g\Mods\LevelPoints.ini") -eq 'first' -and (Get-Content "$g\Save\characters.db") -eq 'second') 'preserve save'
$safe=Restore-ThaiBackup $g (Split-Path $first -Leaf) -IncludeSave
Confirm-Result ((Get-Content "$g\Save\characters.db") -eq 'first' -and (Get-Content "$safe\data\Save\characters.db") -eq 'second') 'restore save'
$safe=Restore-ThaiBackup $g (Split-Path $second -Leaf) -IncludeSave
Confirm-Result ((Get-Content "$g\Mods\LevelPoints.dll") -eq 'second') 'second'
[IO.File]::WriteAllText("$first\data\Mods\LevelPoints.dll",'corrupt')
$blocked=$false
try{Restore-ThaiBackup $g (Split-Path $first -Leaf)}catch{$blocked=$true}
Confirm-Result ($blocked -and (Get-Content "$g\Mods\LevelPoints.dll") -eq 'second') 'corrupt snapshot'
$handle=[IO.File]::Open("$g\Mods\LevelPoints.ini",'Open','ReadWrite','None')
$blocked=$false
try{New-ThaiBackup $g}catch{$blocked=$true}finally{$handle.Dispose()}
Confirm-Result $blocked 'locked file'
Confirm-Result ((Get-ThaiReleaseStatus 'v4.10.0.0' '4.2.1.0' '4.2.1.0') -like 'มีรุ่นใหม่*') 'numeric version'
Confirm-Result ((Get-ThaiReleaseStatus 'v4.2.1.0' '4.2.1.0' '4.2.1.0') -like 'ตรง*') 'current'
[void][IO.Directory]::CreateDirectory("$g\Mods\ThaiRPG_Models")
[void][IO.Directory]::CreateDirectory("$g\sprites")
[IO.File]::WriteAllText("$g\sprites\retired.cub",'legacy')
$hash=(Get-FileHash "$g\sprites\retired.cub").Hash
[pscustomobject]@{Name='retired.cub';Original='absent';Installed=$hash}|Export-Csv -NoTypeInformation "$g\Mods\ThaiRPG_Models\installed.csv"
$result=Test-ThaiInstallation $g $root
Confirm-Result ($result -match 'ทะเบียนรุ่นก่อน 1 ไฟล์') 'legacy model'
Confirm-Result ($result -match 'ขาดหรือต่างจากแพ็ก Mods\\LevelPoints.dll') 'damaged mod'
@('perf fps=60.0 workingMiB=1024 privateMiB=700 panel=0','perf fps=40.0 workingMiB=980 privateMiB=800 panel=1','chat private','file C:\Users\private\demo')|Set-Content "$g\Mods\LevelPoints.log" -Encoding UTF8
Confirm-Result ((Get-ThaiPerfSummary $g) -match 'เฉลี่ย 50 ') 'perf'
Export-ThaiReport $g "$g\log.zip"
$z=[IO.Compression.ZipFile]::OpenRead("$g\log.zip")
try{
    Confirm-Result ($z.Entries.Count -eq 2) 'report count'
    $reader=[IO.StreamReader]::new($z.GetEntry('LevelPoints.log').Open())
    try{$body=$reader.ReadToEnd()}finally{$reader.Dispose()}
    Confirm-Result ($body -notmatch 'chat private|Users' -and $body -match 'fps=60') 'redaction'
}finally{$z.Dispose()}
$safe=Restore-ThaiBackup $g (Split-Path $empty -Leaf)
Confirm-Result (!(Test-Path "$g\Mods\LevelPoints.dll") -and (Test-Path "$safe\data\Mods\LevelPoints.dll") -and (Test-Path "$g\Save\characters.db")) 'pre-install state'
'PASS backups, restore, corruption, lock, release comparison, integrity, metrics and report'
