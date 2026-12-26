@echo off
setlocal
cd /d "%~dp0"

set "SKIP_TEST="
set "SKIP_PKG="
for %%A in (%*) do (
    if /i "%%~A"=="--no-test" set "SKIP_TEST=1"
    if /i "%%~A"=="--no-package" set "SKIP_PKG=1"
)

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1

cmake --build build
if errorlevel 1 exit /b 1

if not defined SKIP_TEST (
    ctest --test-dir build --output-on-failure
    if errorlevel 1 exit /b 1
)

if not defined SKIP_PKG (
    where python >nul 2>nul
    if errorlevel 1 (
        echo [WARN] python not found in PATH, skip package.py
    ) else (
        python tools\package.py --check
        if errorlevel 1 exit /b 1
    )
)

echo.
echo [OK] build\bin\zhongshengzhimen.exe
endlocal