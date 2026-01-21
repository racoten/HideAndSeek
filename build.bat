@echo off
setlocal enabledelayedexpansion

echo.
echo ============================================
echo   SelfMask PoC Build Script
echo ============================================
echo.

:: Check for compiler
where clang-cl >nul 2>&1
if %errorlevel% equ 0 (
    set COMPILER=clang-cl
    echo [+] Found clang-cl ^(LLVM^)
    goto :build
)

where cl >nul 2>&1
if %errorlevel% equ 0 (
    set COMPILER=cl
    echo [+] Found MSVC cl.exe
    goto :build
)

echo [!] No compiler found!
echo     Please run from Visual Studio Developer Command Prompt
echo     Or install LLVM/Clang and add to PATH
pause
exit /b 1

:build
echo [*] Using compiler: %COMPILER%
echo.

:: Create output directory
if not exist "bin" mkdir bin

:: Build with appropriate compiler
if "%COMPILER%"=="clang-cl" (
    echo [*] Building with Clang-CL ^(LLVM^)...
    clang-cl /std:c++17 /O2 /EHsc /Fe:bin\SelfMaskPOC.exe src\main.cpp /link /SUBSYSTEM:CONSOLE /INCREMENTAL:NO
) else (
    echo [*] Building with MSVC...
    cl /std:c++17 /O2 /EHsc /Fe:bin\SelfMaskPOC.exe src\main.cpp /link /SUBSYSTEM:CONSOLE /INCREMENTAL:NO
)

if %errorlevel% neq 0 (
    echo.
    echo [!] Build failed!
    pause
    exit /b 1
)

echo.
echo ============================================
echo   Build successful!
echo   Output: bin\SelfMaskPOC.exe
echo ============================================
echo.

:: Clean up obj files
del *.obj >nul 2>&1

echo [*] Run bin\SelfMaskPOC.exe to start the demo
echo.
pause
