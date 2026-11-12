@echo off
setlocal enabledelayedexpansion

rem Pick the most recently built Tokri.exe from the standard build directories
set "EXE="
for /f "usebackq delims=" %%F in (`powershell -NoProfile -Command "$c = 'build\Tokri.exe','build\Desktop_Qt_6_12_0_MSVC2022_64bit_Release\Tokri.exe','build\Release\Tokri.exe' | Where-Object { Test-Path $_ }; if ($c) { (Get-Item $c | Sort-Object LastWriteTime -Descending | Select-Object -First 1).FullName }"`) do set "EXE=%%F"

if not defined EXE (
    echo Error: Tokri.exe not found. Please build the project first.
    exit /b 1
)
echo Using build: "%EXE%"

set OUTDIR=dist\Windows
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

rem Stop any running Tokri instance so files in dist\Windows are not locked
taskkill /F /IM Tokri.exe >nul 2>nul

rem Resolve windeployqt from PATH or standard C:\Qt installation
set "WINDEPLOYQT="
where windeployqt >nul 2>nul
if %errorlevel% equ 0 (
    set "WINDEPLOYQT=windeployqt"
) else if exist "C:\Qt\6.12.0\msvc2022_64\bin\windeployqt.exe" (
    set "WINDEPLOYQT=C:\Qt\6.12.0\msvc2022_64\bin\windeployqt.exe"
    set "PATH=C:\Qt\6.12.0\msvc2022_64\bin;%PATH%"
) else (
    for /d %%D in ("C:\Qt\6*") do (
        if exist "%%D\msvc2022_64\bin\windeployqt.exe" (
            set "WINDEPLOYQT=%%D\msvc2022_64\bin\windeployqt.exe"
            set "PATH=%%D\msvc2022_64\bin;%PATH%"
        )
    )
)

if defined WINDEPLOYQT (
    echo Using windeployqt: "!WINDEPLOYQT!"
    "!WINDEPLOYQT!" --dir "%OUTDIR%" "%EXE%"
) else (
    echo Error: windeployqt.exe not found in PATH or C:\Qt.
    exit /b 1
)

rem Copy exe to release (overwrite)
copy /Y "%EXE%" "%OUTDIR%\Tokri.exe"

rem Deploy WebP image format plugin
if not exist "%OUTDIR%\imageformats" mkdir "%OUTDIR%\imageformats"
if exist "C:\Qt\Tools\QtCreator\bin\plugins\imageformats\qwebp.dll" (
    copy /Y "C:\Qt\Tools\QtCreator\bin\plugins\imageformats\qwebp.dll" "%OUTDIR%\imageformats\qwebp.dll"
)

endlocal
