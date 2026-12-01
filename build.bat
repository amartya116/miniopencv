@echo off
rem Build one miniopencv source file with Intel icpx + oneMKL (from vcpkg).
rem
rem Usage (from anywhere):
rem   build.bat                     build src\core\algos\gaussianblur.cpp
rem   build.bat path\to\file.cpp    build that file
rem   build.bat run [file.cpp]      build, then run it
rem   build.bat test                build tests\test_gaussianblur.cpp + gaussianblur.cpp, then run
rem
rem Output goes to build\<name>.exe

setlocal
set "ROOT=%~dp0"
set "VCPKG=C:\vcpkg\installed\x64-windows"
set "VSVARS=C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat"
set "ICXVARS=C:\Program Files (x86)\Intel\oneAPI\compiler\latest\env\vars.bat"

set "RUN="
if /i "%~1"=="test" (
    set "RUN=1"
    set SRC="%ROOT%tests\test_gaussianblur.cpp" "%ROOT%src\core\algos\gaussianblur.cpp"
    set "NAME=test_gaussianblur"
    goto :build
)
if /i "%~1"=="run" (
    set "RUN=1"
    shift
)
set "SRC=%~1"
if "%SRC%"=="" set "SRC=%ROOT%src\core\algos\gaussianblur.cpp"
for %%F in ("%SRC%") do set "NAME=%%~nF"
set "SRC="%SRC%""

:build
set "OUT=%ROOT%build"
if not exist "%OUT%" mkdir "%OUT%"

rem setvars.bat is broken on this machine, so load VS and the Intel compiler directly.
call "%VSVARS%" >nul 2>&1 || goto :fail
call "%ICXVARS%" intel64 >nul 2>&1

icpx -std=c++17 -O2 -Wall -I "%VCPKG%\include" %SRC% "%VCPKG%\lib\mkl_rt.lib" -o "%OUT%\%NAME%.exe" || goto :fail
echo Built %OUT%\%NAME%.exe

if defined RUN (
    rem MKL DLLs live in vcpkg's bin folder
    set "PATH=%VCPKG%\bin;%PATH%"
    "%OUT%\%NAME%.exe"
)
exit /b 0

:fail
echo Build failed.
exit /b 1
