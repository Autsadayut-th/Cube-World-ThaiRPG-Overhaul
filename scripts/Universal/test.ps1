$ErrorActionPreference='Stop'
$root=Join-Path (Get-Location) 'scripts\Universal\source'
$test=Join-Path $env:TEMP ("ThaiTest-"+[guid]::NewGuid())
$game="$test\ไทย [2]\steamapps\common\Cube World"
[IO.Directory]::CreateDirectory($game) | Out-Null
[IO.File]::WriteAllText("$game\cubeworld.exe",'fake')
[IO.Directory]::CreateDirectory("$test\steamapps") | Out-Null
[IO.File]::WriteAllText("$test\steamapps\libraryfolders.vdf",('"path" "'+$test.Replace('\','\\')+'\\ไทย [2]"'))
. "$root\ThaiSetup.ps1" -GameDir $game
if((Find-CubeWorld @($test)) -ne $game){throw 'Steam detection'}
if(![IO.File]::Exists("$game\CubeModLoader.fip")){throw 'loader'}
[IO.File]::WriteAllText("$game\CubeWorldRetouch.fip",'fake')
[IO.Directory]::CreateDirectory("$game\Mods\CubeWorldRetouch") | Out-Null
[IO.File]::WriteAllText("$game\Mods\CubeWorldRetouch\dict_en.xml",'<root><name id="BrownCat">cat</name></root>')
Install-Thai $game
if([IO.File]::Exists("$game\CubeModLoader.fip") -or ![IO.File]::ReadAllText("$game\Mods\CubeWorldRetouch\dict_en.xml").Contains('แมว')){throw 'Retouch'}
$ui=(Get-Command Show-ThaiInstaller).Definition.Replace('$PSScriptRoot\ThaiCube.ico','$root\ThaiCube.ico').Replace('[void]$form.ShowDialog()', '$path.Text=$game; & $refresh; if(!$install.Enabled){throw "button"}; $form.Text')
& ([scriptblock]::Create($ui))
'PASS'


