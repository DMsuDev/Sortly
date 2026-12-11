@echo off
setlocal EnableDelayedExpansion

:: ==============================================================================
::  SORTLY - WEB DEVELOPMENT SERVER
:: ==============================================================================
::  Description: Serves the Emscripten WebAssembly build locally via emrun
::               with COOP/COEP headers enabled for SharedArrayBuffer support.
::
::  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
:: ==============================================================================

set "PRESET=web-dev"
set "CONFIG=Debug"
set "PORT=8080"
set "DO_BUILD=0"

:: Resolve repository root (one level up from scripts/)
for %%I in ("%~dp0..") do set "ROOT_DIR=%%~fI"

:: ------------------------------------------------------------------------------
::  Argument Parsing
:: ------------------------------------------------------------------------------
:parse_args
if "%~1"=="" goto :args_done

if /I "%~1"=="-h"        goto :show_help
if /I "%~1"=="--help"    goto :show_help
if /I "%~1"=="-b"        ( set "DO_BUILD=1" & shift & goto :parse_args )
if /I "%~1"=="--build"   ( set "DO_BUILD=1" & shift & goto :parse_args )
if /I "%~1"=="--dist"    ( set "PRESET=web-dist" & set "CONFIG=Release" & shift & goto :parse_args )

if /I "%~1"=="-c" (
    if "%~2"=="" ( echo [ERROR] Missing value for %~1. & exit /b 1 )
    set "CONFIG=%~2"
    shift & shift & goto :parse_args
)
if /I "%~1"=="--config" (
    if "%~2"=="" ( echo [ERROR] Missing value for %~1. & exit /b 1 )
    set "CONFIG=%~2"
    shift & shift & goto :parse_args
)
if /I "%~1"=="-p" (
    if "%~2"=="" ( echo [ERROR] Missing value for %~1. & exit /b 1 )
    set "PORT=%~2"
    shift & shift & goto :parse_args
)
if /I "%~1"=="--port" (
    if "%~2"=="" ( echo [ERROR] Missing value for %~1. & exit /b 1 )
    set "PORT=%~2"
    shift & shift & goto :parse_args
)

echo [ERROR] Unknown option: "%~1"
echo         Run "%~nx0 --help" for usage information.
exit /b 1

:args_done

:: Normalize configuration casing
if /I "%CONFIG%"=="debug"          set "CONFIG=Debug"
if /I "%CONFIG%"=="relwithdebinfo" set "CONFIG=RelWithDebInfo"
if /I "%CONFIG%"=="release"        set "CONFIG=Release"

set "BUILD_DIR=%ROOT_DIR%\build\%PRESET%"
set "HTML_PATH=%BUILD_DIR%\bin\%CONFIG%\index.html"

:: ------------------------------------------------------------------------------
::  Environment Validation (Emscripten SDK)
:: ------------------------------------------------------------------------------
if not defined EMSDK (
    for %%I in ("emrun.bat") do set "EMRUN_BIN=%%~$PATH:I"
    if defined EMRUN_BIN (
        for %%D in ("!EMRUN_BIN!\..\..\..") do set "EMSDK=%%~fD"
    )
)

if not defined EMSDK (
    echo [ERROR] EMSDK environment variable is not set and 'emrun' was not found in PATH.
    echo         Install emsdk and run 'emsdk_env.bat' or set the EMSDK variable.
    exit /b 1
)

set "EMRUN_PY=%EMSDK%\upstream\emscripten\emrun.py"
if not exist "%EMRUN_PY%" (
    echo [ERROR] Could not find emrun.py at: "%EMRUN_PY%"
    exit /b 1
)

:: Prefer Emscripten's bundled Python if available, otherwise fall back to system python
set "PYTHON_EXE=python"
for /d %%P in ("%EMSDK%\python\*") do (
    if exist "%%~fP\python.exe" set "PYTHON_EXE=%%~fP\python.exe"
)

:: ------------------------------------------------------------------------------
::  Optional Configure & Build
:: ------------------------------------------------------------------------------
if "%DO_BUILD%"=="1" (
    echo [INFO] Configuring preset "%PRESET%"...
    cmake --preset "%PRESET%" -S "%ROOT_DIR%"
    if errorlevel 1 (
        echo [ERROR] CMake configuration failed.
        exit /b 1
    )

    echo [INFO] Building configuration "%CONFIG%"...
    cmake --build "%BUILD_DIR%" --config "%CONFIG%"
    if errorlevel 1 (
        echo [ERROR] Build failed.
        exit /b 1
    )
)

:: ------------------------------------------------------------------------------
::  Build Output Validation
:: ------------------------------------------------------------------------------
if not exist "%BUILD_DIR%" (
    echo [ERROR] Build directory not found:
    echo         "%BUILD_DIR%"
    echo.
    echo         Configure and build the project first, or run this script with --build:
    echo           %~nx0 --build
    exit /b 1
)

if not exist "%HTML_PATH%" (
    echo [ERROR] Web bundle not found:
    echo         "%HTML_PATH%"
    echo.
    echo         Build the "%CONFIG%" configuration first, or run this script with --build:
    echo           %~nx0 --config %CONFIG% --build
    exit /b 1
)

:: ------------------------------------------------------------------------------
::  Start Local Server
:: ------------------------------------------------------------------------------
echo ==============================================================================
echo   Sortly Web Server
echo   Preset : %PRESET% (%CONFIG%)
echo   URL    : http://localhost:%PORT%
echo   Press Ctrl+C to stop the server.
echo ==============================================================================

"%PYTHON_EXE%" "%EMRUN_PY%" --no_browser --port %PORT% "%HTML_PATH%"
exit /b %ERRORLEVEL%

:: ------------------------------------------------------------------------------
::  Help Message
:: ------------------------------------------------------------------------------
:show_help
echo Usage: %~nx0 [options]
echo.
echo Serves the Sortly WebAssembly application locally using Emscripten's emrun.
echo.
echo Options:
echo   -h, --help              Show this help message and exit.
echo   -b, --build             Configure and build the target before starting the server.
echo   -c, --config ^<cfg^>      Build configuration: Debug, RelWithDebInfo, Release (default: Debug).
echo       --dist              Use the 'web-dist' preset (LTO Release build).
echo   -p, --port ^<port^>       Local HTTP port to bind to (default: 8080).
echo.
echo Examples:
echo   %~nx0                   Serve existing Debug build on port 8080
echo   %~nx0 --build           Configure, build Debug, and start server
echo   %~nx0 --dist --build    Configure, build Release with LTO, and start server
echo   %~nx0 -c Release -p 9000
exit /b 0
