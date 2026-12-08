@echo off
rem ---------------------------------------------------------------------------
rem  GameBoy hub - one click: check the machine, build, test, play.
rem
rem  Double-click this file. It checks the toolchain first and installs only
rem  what is missing: CMake, the Visual Studio C++ build tools and SFML 3.
rem  Anything already on the machine is reused as it is, so a second run goes
rem  straight to configuring. Then it builds every target, runs the core test
rem  suite and opens the game window.
rem
rem  Point it at an existing SFML 3 install when you have one:
rem      set SFML_DIR=C:\path\to\SFML
rem      run.bat
rem  Extra arguments are passed straight to CMake.
rem
rem  For a build-only check (no game window), run with GAMEBOY_NO_RUN=1.
rem ---------------------------------------------------------------------------

setlocal EnableExtensions
cd /d "%~dp0"
title GameBoy hub

set "BUILD_DIR=build"
set "DEPS=%~dp0.deps"
set "LOG=%TEMP%\gameboy-build.log"
set "TESTLOG=%TEMP%\gameboy-tests.log"
set "EXTRA=%*"
set "SFML_PREFIX="
set "COPY_DLLS="
set "CMAKE_VER=?"
set "STATIC=-DSFML_STATIC_LIBRARIES=ON"
set "FRESH_DEPS="

echo.
echo   GameBoy hub - Snake, Hangman and Wordle
echo   =======================================
echo.

rem ===========================================================================
rem  1 of 4 - dependencies: look first, install only what is missing
rem ===========================================================================
echo   [1/4] Checking dependencies...

call :find_cmake
if errorlevel 1 (
  echo         CMake is missing - installing it with winget...
  call :winget_install Kitware.CMake
  call :refresh_path
  call :find_cmake
  if errorlevel 1 goto no_cmake
)
set "CMAKE_VER="
for /f "tokens=3" %%V in ('"%CMAKE%" --version 2^>nul') do if not defined CMAKE_VER set "CMAKE_VER=%%V"
if not defined CMAKE_VER set "CMAKE_VER=?"
echo         CMake %CMAKE_VER% - ready

set "COMPILER="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" for /f "usebackq delims=" %%V in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "MSVC_DIR=%%V"
if defined MSVC_DIR set "COMPILER=MSVC"
if not defined COMPILER (
  where g++ >nul 2>&1
  if not errorlevel 1 set "COMPILER=MinGW"
)

if defined COMPILER goto compiler_ready
echo         No C++ compiler found - installing the Visual Studio build tools...
echo         (a few GB the first time, and Windows will ask for permission)
call :winget_install Microsoft.VisualStudio.2022.BuildTools "--wait --passive --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
call :refresh_path
set "MSVC_DIR="
if exist "%VSWHERE%" for /f "usebackq delims=" %%V in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "MSVC_DIR=%%V"
if not defined MSVC_DIR if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "MSVC_DIR=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
if not defined MSVC_DIR goto no_compiler
set "COMPILER=MSVC"

:compiler_ready
call :probe_compiler
if errorlevel 1 goto compiler_unknown
if "%COMPILER%"=="MSVC" (
  echo         MSVC C++ toolchain - ready
) else (
  echo         MinGW g++ - ready
)
goto check_sfml_dirs

:compiler_unknown
echo         C++ toolchain - ready

:check_sfml_dirs
call :check_sfml "%SFML_DIR%"
if not errorlevel 1 goto sfml_ready
call :check_sfml "%CMAKE_PREFIX_PATH%"
if not errorlevel 1 goto sfml_ready
call :check_sfml "%VCPKG_ROOT%\installed\x64-windows"
if not errorlevel 1 goto sfml_ready

for /d %%D in (
  "%DEPS%\SFML*"
  "%USERPROFILE%\SFML*"
  "C:\SFML*"
  "C:\Program Files\SFML*"
  "C:\Program Files (x86)\SFML*"
  "%LOCALAPPDATA%\SFML*"
  "C:\vcpkg\installed\x64-windows"
  "C:\msys64\ucrt64"
) do (
  call :check_sfml "%%~fD"
  if not errorlevel 1 goto sfml_ready
  call :check_sfml "%%~fD\install"
  if not errorlevel 1 goto sfml_ready
  call :check_sfml "%%~fD\x64"
  if not errorlevel 1 goto sfml_ready
)

set "FRESH_DEPS=1"
echo         SFML 3 is missing - downloading it (about 37 MB, one time)...
if "%COMPILER%"=="MSVC" (set "SFML_PKG=vc17") else (set "SFML_PKG=gcc-14.2.0-mingw")
set "SFML_URL=https://www.sfml-dev.org/files/SFML-3.0.2-windows-%SFML_PKG%-64-bit.zip"
set "SFML_ZIP=%TEMP%\SFML-3.0.2-windows-%SFML_PKG%-64-bit.zip"
if exist "%SFML_ZIP%" goto sfml_unzip
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -UseBasicParsing -Uri '%SFML_URL%' -OutFile '%SFML_ZIP%'"
if errorlevel 1 (
  if exist "%SFML_ZIP%" del /q "%SFML_ZIP%"
  goto no_network
)

:sfml_unzip
if not exist "%DEPS%" mkdir "%DEPS%"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; Expand-Archive -LiteralPath '%SFML_ZIP%' -DestinationPath '%DEPS%' -Force"
if errorlevel 1 goto sfml_failed
for /d %%D in ("%DEPS%\SFML-3*") do set "SFML_PREFIX=%%~fD"
call :check_sfml "%SFML_PREFIX%"
if errorlevel 1 goto sfml_failed

:sfml_ready
echo         SFML 3 - ready at %SFML_PREFIX%

rem ===========================================================================
rem  2 of 4 - configure and build
rem ===========================================================================
echo.
echo   [2/4] Configuring and building...
if defined FRESH_DEPS if exist "%BUILD_DIR%\CMakeCache.txt" (
  echo         SFML was just installed - starting from a clean build folder...
  rmdir /s /q "%BUILD_DIR%"
)
call :compile
if errorlevel 1 (
  echo         Static SFML did not link - retrying with the shared libraries...
  if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
  set "STATIC=-DSFML_STATIC_LIBRARIES=OFF"
  set "COPY_DLLS=1"
  call :compile
  if errorlevel 1 goto failed
)

set "BIN=%BUILD_DIR%"
if exist "%BUILD_DIR%\Release\gameboy.exe" set "BIN=%BUILD_DIR%\Release"
if defined COPY_DLLS if exist "%SFML_PREFIX%\bin\*.dll" copy /y "%SFML_PREFIX%\bin\*.dll" "%BIN%" >nul

rem ===========================================================================
rem  3 of 4 - tests always run: the core builds without SFML
rem ===========================================================================
echo   [3/4] Running the core tests...
if not exist "%BIN%\test_core.exe" goto tests_missing
"%BIN%\test_core.exe" > "%TESTLOG%" 2>&1
if errorlevel 1 goto tests_failed
for /f "delims=" %%L in ('findstr /C:"checks passed" "%TESTLOG%"') do echo         %%L
for /f "delims=" %%L in ('findstr /C:"ALL TESTS PASSED" "%TESTLOG%"') do echo         %%L

if not exist "%BIN%\gameboy.exe" goto unbuilt
if defined GAMEBOY_NO_RUN goto done

rem ===========================================================================
rem  4 of 4 - play
rem ===========================================================================
echo.
echo   [4/4] Starting the game...
start "" "%BIN%\gameboy.exe"
exit /b 0

:done
echo.
echo   Build and tests finished. Run "%BIN%\gameboy.exe" to play.
exit /b 0

rem ===========================================================================
rem  Subroutines
rem ===========================================================================
:compile
"%CMAKE%" -S . -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=%SFML_PREFIX%" %STATIC% %EXTRA% > "%LOG%" 2>&1
if errorlevel 1 exit /b 1
"%CMAKE%" --build "%BUILD_DIR%" --config Release >> "%LOG%" 2>&1
if errorlevel 1 exit /b 1
exit /b 0

rem  Ask CMake which compiler it will really use, so the SFML package that gets
rem  downloaded matches the linker that will consume it. CMake picks the
rem  generator and compiler, not this script, so guessing here is wrong on a
rem  machine that has both MSVC and MinGW installed.
:probe_compiler
set "PROBE=%TEMP%\gameboy-probe"
if exist "%PROBE%" rmdir /s /q "%PROBE%"
mkdir "%PROBE%" >nul 2>&1
>  "%PROBE%\CMakeLists.txt" echo cmake_minimum_required(VERSION 3.16)
>> "%PROBE%\CMakeLists.txt" echo project(probe LANGUAGES CXX)
>> "%PROBE%\CMakeLists.txt" echo add_executable(probe main.cpp)
>  "%PROBE%\main.cpp" echo int main() { return 0; }
"%CMAKE%" -S "%PROBE%" -B "%PROBE%\build" >nul 2>&1
if errorlevel 1 (
  rmdir /s /q "%PROBE%" 2>nul
  exit /b 1
)
set "PROBE_CC="
for /f "usebackq tokens=1,2 delims==" %%A in ("%PROBE%\build\CMakeCache.txt") do if /i "%%A"=="CMAKE_CXX_COMPILER:FILEPATH" set "PROBE_CC=%%B"
rmdir /s /q "%PROBE%" 2>nul
if not defined PROBE_CC exit /b 1
echo %PROBE_CC% | findstr /I /C:"cl.exe" >nul
if errorlevel 1 set "COMPILER=MinGW"
if not errorlevel 1 set "COMPILER=MSVC"
exit /b 0

:find_cmake
set "CMAKE="
where cmake >nul 2>&1
if not errorlevel 1 set "CMAKE=cmake"
if defined CMAKE exit /b 0
for %%C in (
  "%ProgramFiles%\CMake\bin\cmake.exe"
  "%ProgramFiles(x86)%\CMake\bin\cmake.exe"
  "%LOCALAPPDATA%\Programs\CMake\bin\cmake.exe"
) do if exist "%%~C" (
  set "CMAKE=%%~C"
  exit /b 0
)
exit /b 1

rem  A usable SFML 3 prefix has lib\cmake\SFML\SFMLConfigVersion.cmake whose
rem  version starts with 3. Anything else (SFML 2, a partial copy) is rejected.
:check_sfml
if "%~1"=="" exit /b 1
set "SFML_CFG=%~1\lib\cmake\SFML\SFMLConfigVersion.cmake"
if not exist "%SFML_CFG%" exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -Command "$f='%SFML_CFG%'; if (Select-String -LiteralPath $f -Pattern 'PACKAGE_VERSION .3\.' -Quiet) { exit 0 } else { exit 1 }" >nul 2>&1
if errorlevel 1 exit /b 1
set "SFML_PREFIX=%~1"
exit /b 0

:winget_install
where winget >nul 2>&1
if errorlevel 1 (
  echo         winget is not available on this machine.
  exit /b 1
)
winget install --id %~1 -e --source winget --accept-package-agreements --accept-source-agreements --silent %2
exit /b 0

:refresh_path
for /f "usebackq delims=" %%P in (`powershell -NoProfile -Command "[Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')"`) do set "PATH=%%P;%PATH%"
exit /b 0

rem ===========================================================================
rem  Failure paths
rem ===========================================================================
:no_cmake
echo.
echo   CMake could not be installed automatically.
echo   Install CMake 3.16 or newer from https://cmake.org/download/ and run this
echo   file again.
goto fail_pause

:no_compiler
echo.
echo   No C++ compiler could be installed automatically.
echo   Install "Desktop development with C++" from the Visual Studio Build Tools
echo   (https://aka.ms/vs/17/release/vs_BuildTools.exe) and run this file again.
goto fail_pause

:no_network
echo.
echo   SFML 3 could not be downloaded. Check the internet connection, or install
echo   SFML 3 yourself and point this launcher at it:
echo       set SFML_DIR=C:\path\to\SFML
echo       run.bat
goto fail_pause

:sfml_failed
echo.
echo   SFML 3 was downloaded but could not be unpacked into .deps
echo   Delete that folder and run this file again.
goto fail_pause

:tests_missing
echo.
echo   test_core.exe was not produced, so the build did not finish.
goto failed

:tests_failed
echo.
echo   The core test suite reported a failure:
echo   ---------------------------------------
type "%TESTLOG%"
goto fail_pause

:unbuilt
echo.
echo   The core tests pass, but the game front end was not built. SFML 3 was
echo   found at %SFML_PREFIX% and CMake still skipped it, which usually means the
echo   package is SFML 2, is 32-bit, or was built for a different compiler.
echo   Point SFML_DIR at a matching SFML 3 build and run this file again.
goto fail_pause

:failed
echo.
echo   Build failed. Last lines of the log:
echo   -----------------------------------
powershell -NoProfile -Command "Get-Content -LiteralPath '%LOG%' -Tail 25" 2>nul || type "%LOG%"
goto fail_pause

:fail_pause
echo.
if not defined GAMEBOY_NO_RUN pause
exit /b 1
