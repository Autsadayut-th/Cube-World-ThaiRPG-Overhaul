@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
set "D=dev\ThaiRPG32\nova"
if not exist "%D%" mkdir "%D%"
rc /nologo /fo %D%\LevelPoints.res src\LevelPoints.rc || exit /b 1
cl /nologo /O2 /MT /utf-8 /LD /Fe:%D%\LevelPoints.dll /Fo:%D%\ src\LevelPoints.c src\Overlay.cpp %D%\LevelPoints.res user32.lib gdi32.lib d3d11.lib d3dcompiler.lib || exit /b 1
cl /nologo /O2 /MT /utf-8 /Fe:%D%\test.exe /Fo:%D%\ dev\ThaiRPG32\test.c user32.lib gdi32.lib || exit /b 1
%D%\test.exe || exit /b 1
dumpbin /nologo /exports %D%\LevelPoints.dll | findstr "MakeMod ModMajor ModMinor ModPre"

