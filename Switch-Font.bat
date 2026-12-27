@echo off
chcp 65001 >nul
setlocal
set "MOD_DIR=%~dp0"
set "GAME_DIR=C:\Program Files (x86)\Steam\steamapps\common\Cube World"
set "FONT_FILE=%MOD_DIR%mod\fonts\ChakraPetch-Bold.ttf"

if not exist "%FONT_FILE%" (
    echo [ERROR] ไม่พบไฟล์ฟอนต์ %FONT_FILE%
    pause
    exit /b 1
)

copy /Y "%FONT_FILE%" "%MOD_DIR%mod\resource1.dat" >nul
copy /Y "%FONT_FILE%" "%MOD_DIR%mod\resource2.dat" >nul
copy /Y "%FONT_FILE%" "%MOD_DIR%mod\Mods\ThaiMod\font.ttf" >nul
if exist "%GAME_DIR%\cubeworld.exe" (
    copy /Y "%FONT_FILE%" "%GAME_DIR%\resource1.dat" >nul
    copy /Y "%FONT_FILE%" "%GAME_DIR%\resource2.dat" >nul
    if not exist "%GAME_DIR%\Mods\ThaiMod" mkdir "%GAME_DIR%\Mods\ThaiMod" 2>nul
    copy /Y "%FONT_FILE%" "%GAME_DIR%\Mods\ThaiMod\font.ttf" >nul
)
echo [สำเร็จ] ติดตั้งฟอนต์ไทย Chakra Petch Bold เรียบร้อยแล้ว!
pause
