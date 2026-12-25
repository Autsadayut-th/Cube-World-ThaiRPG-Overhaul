@echo off
chcp 65001 >nul
setlocal
set "MOD_DIR=%~dp0"
set "GAME_DIR=C:\Program Files (x86)\Steam\steamapps\common\Cube World"

echo ============================================
echo   Cube World - Thai Font Switcher
echo ============================================
echo เลือกฟอนต์ภาษาไทยที่ต้องการใช้ (อัปเดตทั้ง resource1, resource2 และ arial redirect):
echo   [1] Chakra Petch Bold        (แนะนำ - เหลี่ยมสไตล์เกม เข้ากับ Cube World!)
echo   [2] Kanit Bold               (หนา โมเดิร์น อ่านสบาย)
echo   [3] IBM Plex Sans Thai Bold  (คมชัด อ่านง่ายทุกขนาด)
echo   [4] Tahoma Bold              (หัวชัด ฟอนต์มาตรฐาน Windows)
echo   [5] Leelawadee UI Bold       (เรียบสมัยใหม่)
echo   [6] Leelawadee Bold          (ไฟล์เล็ก กระทัดรัด)
echo   [0] ยกเลิก
echo.
set /p CHOICE=กรุณาเลือกหมายเลข: 

if "%CHOICE%"=="1" set "FONT_FILE=%MOD_DIR%mod\fonts\ChakraPetch-Bold.ttf"
if "%CHOICE%"=="2" set "FONT_FILE=%MOD_DIR%mod\fonts\Kanit-Bold.ttf"
if "%CHOICE%"=="3" set "FONT_FILE=%MOD_DIR%mod\fonts\IBMPlexSansThai-Bold.ttf"
if "%CHOICE%"=="4" set "FONT_FILE=%MOD_DIR%mod\fonts\Tahoma-Bold.ttf"
if "%CHOICE%"=="5" set "FONT_FILE=%MOD_DIR%mod\fonts\LeelawadeeUI-Bold.ttf"
if "%CHOICE%"=="6" set "FONT_FILE=%MOD_DIR%mod\fonts\Leelawadee-Bold.ttf"
if "%CHOICE%"=="0" exit /b 0
if not defined FONT_FILE (
    echo [ERROR] ตัวเลือกไม่ถูกต้อง
    pause
    exit /b 1
)

copy /Y "%FONT_FILE%" "%MOD_DIR%mod\resource1.dat" >nul
copy /Y "%FONT_FILE%" "%MOD_DIR%mod\resource2.dat" >nul
copy /Y "%FONT_FILE%" "%MOD_DIR%mod\Mods\ThaiMod\font.ttf" >nul
copy /Y "%FONT_FILE%" "%GAME_DIR%\resource1.dat" >nul
copy /Y "%FONT_FILE%" "%GAME_DIR%\resource2.dat" >nul
if not exist "%GAME_DIR%\Mods\ThaiMod" mkdir "%GAME_DIR%\Mods\ThaiMod" 2>nul
copy /Y "%FONT_FILE%" "%GAME_DIR%\Mods\ThaiMod\font.ttf" >nul
echo.
echo [สำเร็จ] เปลี่ยนฟอนต์ไทยครบทั้ง 3 จุดเรียบร้อยแล้ว! รีสตาร์ทเกมเพื่อดูผลลัพธ์
pause
