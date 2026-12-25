$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\..\.."
$d='scripts\Universal\source'
$exe='dist\Install-Thai.exe'
Compress-Archive -Path "scripts\Universal\ThaiCube.ico","$d\Data","$d\ThaiSetup.ps1","$d\OFL-ChakraPetch.txt","$d\README-TH.txt" -DestinationPath scripts\Universal\package.zip -Force
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /win32icon:scripts\Universal\ThaiCube.ico /out:$exe /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll /resource:scripts\Universal\package.zip,package scripts\Universal\Launcher.cs
if($LASTEXITCODE){throw 'Build failed'}
Compress-Archive -Path $exe,"$d\README-TH.txt","$d\OFL-ChakraPetch.txt" -DestinationPath "dist\CubeWorld-Thai-Universal.zip" -Force


