@echo off
setlocal enabledelayedexpansion

echo.
echo ============================================
echo   SelfMask PoC Build Script (DEBUG)
echo   - No optimizations for cleaner disassembly
echo   - Better for Process Hacker inspection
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

:: Build with appropriate compiler - DEBUG MODE (no optimizations)
if "%COMPILER%"=="clang-cl" (
    echo [*] Building with Clang-CL ^(LLVM^) - DEBUG MODE...
    clang-cl /std:c++17 /Od /Zi /EHsc /Fe:bin\SelfMaskPOC_debug.exe src\main.cpp /link /SUBSYSTEM:CONSOLE /DEBUG /INCREMENTAL:NO
) else (
    echo [*] Building with MSVC - DEBUG MODE...
    cl /std:c++17 /Od /Zi /EHsc /Fe:bin\SelfMaskPOC_debug.exe src\main.cpp /link /SUBSYSTEM:CONSOLE /DEBUG /INCREMENTAL:NO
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
echo   Output: bin\SelfMaskPOC_debug.exe
echo   PDB:    bin\SelfMaskPOC_debug.pdb
echo ============================================
echo.

:: Clean up obj files
del *.obj >nul 2>&1

echo [*] Debug build has no optimizations - functions are easier to inspect
echo [*] Run bin\SelfMaskPOC_debug.exe to start the demo
echo.
pause
