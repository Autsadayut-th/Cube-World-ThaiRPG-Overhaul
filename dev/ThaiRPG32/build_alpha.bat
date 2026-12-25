@echo off
setlocal
set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" (
    call "%VCVARS%" >nul
    rc /nologo /fo dev\ThaiRPG32\LevelPoints.res src\LevelPoints.rc
    if errorlevel 1 exit /b 1
    cl /nologo /O2 /MT /utf-8 /LD /Fe:dev\ThaiRPG32\LevelPoints.dll /Fo:dev\ThaiRPG32\ src\LevelPoints.c src\Overlay.cpp dev\ThaiRPG32\LevelPoints.res user32.lib gdi32.lib d3d11.lib d3dcompiler.lib
    if errorlevel 1 exit /b 1
    rc /nologo /fo dev\ThaiRPG32\ItemDetails.res src\ItemDetails.rc
    if errorlevel 1 exit /b 1
    cl /nologo /O2 /MT /utf-8 /LD /Fe:mod\Mods\ItemDetails.dll /Fo:dev\ThaiRPG32\ src\ItemDetails.c src\ItemOverlay.cpp dev\ThaiRPG32\ItemDetails.res user32.lib gdi32.lib d3d11.lib d3dcompiler.lib
    if errorlevel 1 exit /b 1
    cl /nologo /O2 /MT /utf-8 /Fe:dev\ThaiRPG32\test.exe /Fo:dev\ThaiRPG32\ dev\ThaiRPG32\test.c user32.lib gdi32.lib
    if errorlevel 1 exit /b 1
    cl /nologo /O2 /MT /utf-8 /Fe:dev\ThaiRPG32\render_previews.exe /Fo:dev\ThaiRPG32\ dev\ThaiRPG32\render_previews.c user32.lib gdi32.lib
    if errorlevel 1 exit /b 1
    cl /nologo /O2 /MT /utf-8 /Fe:dev\ThaiRPG32\ThaiRPG-Swap.exe /Fo:dev\ThaiRPG32\swap_ src\ThaiRPG-Swap.c user32.lib shell32.lib
    if errorlevel 1 exit /b 1
) else (
    echo [INFO] MSVC not found, building with LLVM-MinGW clang...
    x86_64-w64-mingw32-windres src\LevelPoints.rc -O coff -o dev\ThaiRPG32\LevelPoints_res.o
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang -c -O2 -fms-extensions -fexceptions -fseh-exceptions -Xclang -fasync-exceptions src\LevelPoints.c -o dev\ThaiRPG32\LevelPoints.o
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang++ -c -O2 -fno-exceptions -fno-rtti src\Overlay.cpp -o dev\ThaiRPG32\Overlay.o
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang -shared -O2 dev\ThaiRPG32\LevelPoints.o dev\ThaiRPG32\Overlay.o dev\ThaiRPG32\LevelPoints_res.o -o dev\ThaiRPG32\LevelPoints.dll -luser32 -lgdi32 -ld3d11 -ld3dcompiler -static-libgcc
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-windres src\ItemDetails.rc -O coff -o dev\ThaiRPG32\ItemDetails_res.o
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang -c -O2 -fms-extensions -fexceptions -fseh-exceptions -Xclang -fasync-exceptions src\ItemDetails.c -o dev\ThaiRPG32\ItemDetails.o
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang++ -c -O2 -fno-exceptions -fno-rtti src\ItemOverlay.cpp -o dev\ThaiRPG32\ItemOverlay.o
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang -shared -O2 dev\ThaiRPG32\ItemDetails.o dev\ThaiRPG32\ItemOverlay.o dev\ThaiRPG32\ItemDetails_res.o -o mod\Mods\ItemDetails.dll -luser32 -lgdi32 -ld3d11 -ld3dcompiler -static-libgcc
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang -O2 -fms-extensions -fexceptions -fseh-exceptions -Xclang -fasync-exceptions dev\ThaiRPG32\test.c -o dev\ThaiRPG32\test.exe -luser32 -lgdi32 -static-libgcc
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang -O2 -fms-extensions -fexceptions -fseh-exceptions -Xclang -fasync-exceptions -municode dev\ThaiRPG32\render_previews.c -o dev\ThaiRPG32\render_previews.exe -luser32 -lgdi32 -static-libgcc
    if errorlevel 1 exit /b 1
    x86_64-w64-mingw32-clang -O2 -mwindows -municode src\ThaiRPG-Swap.c -o dev\ThaiRPG32\ThaiRPG-Swap.exe -luser32 -lshell32 -lkernel32 -static-libgcc
    if errorlevel 1 exit /b 1
)
dev\ThaiRPG32\test.exe
if %errorlevel% neq 0 exit /b 1
where dumpbin >nul 2>nul
if %errorlevel% equ 0 (
    echo === IMPORTS ===
    dumpbin /nologo /imports dev\ThaiRPG32\LevelPoints.dll | findstr /i ".dll"
    echo === EXPORTS ===
    dumpbin /nologo /exports dev\ThaiRPG32\LevelPoints.dll | findstr /i "MakeMod ModMajor ModMinor ModPre"
    exit /b 0
)
set "OBJDUMP=llvm-objdump"
where llvm-objdump >nul 2>nul
if %errorlevel% neq 0 set "OBJDUMP=%LOCALAPPDATA%\Android\Sdk\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-objdump.exe"
if exist "%OBJDUMP%" (
    echo === IMPORTS ===
    "%OBJDUMP%" -p dev\ThaiRPG32\LevelPoints.dll | findstr /i "DLL Name:"
    echo === EXPORTS ===
    "%OBJDUMP%" -p dev\ThaiRPG32\LevelPoints.dll | findstr /i "MakeMod ModMajor ModMinor ModPre LevelPoints"
)
exit /b 0
