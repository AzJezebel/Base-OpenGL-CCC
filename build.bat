@echo off
rem Builds what changed, then starts the app. For every day, once setup.bat was run a first time.
rem
rem    build.bat            Debug, then starts the app
rem    build.bat release    Release, then starts the app
rem    build.bat norun      only builds. Can be combined: build.bat release norun
setlocal
cd /d "%~dp0" || exit /b 1

set "BUILD_CONFIG=Debug"
set "START_APP=1"
:options
if "%~1"=="" goto :check
if /i "%~1"=="debug" (
	set "BUILD_CONFIG=Debug"
) else if /i "%~1"=="release" (
	set "BUILD_CONFIG=Release"
) else if /i "%~1"=="norun" (
	set "START_APP="
) else (
	echo Unknown option "%~1". Use: debug, release, norun
	exit /b 1
)
shift
goto :options

:check
set "APP_FILE=bin\%BUILD_CONFIG%\BaseOpenGL CCC.exe"
if not exist "build\CMakeCache.txt" (
	echo The project is not set up yet. Run setup.bat first.
	goto :fail
)

rem Windows does not replace a program that is running
:running
if not exist "%APP_FILE%" goto :files
2>nul ( >>"%APP_FILE%" (call ) ) && goto :files
echo The app is still open. Save your level, close the app, then come back here.
pause
goto :running

rem Files were added or removed: Visual Studio only sees them after CMake wrote its project again
:files
if not exist "build\CMakeFiles\VerifyGlobs.cmake" goto :generate
cmake -P "build\CMakeFiles\VerifyGlobs.cmake" 2>&1 | findstr /c:"GLOB mismatch" >nul
if errorlevel 1 goto :build
:generate
echo Files were added or removed, updating the project...
cmake -S . -B build >nul
if errorlevel 1 goto :fail

:build
echo Building %BUILD_CONFIG%...
cmake --build build --config %BUILD_CONFIG% --target BaseOpenGL_CCC --parallel -- /nologo /v:minimal
if errorlevel 1 goto :fail

echo.
echo Done: %APP_FILE%
if defined START_APP start "" "%APP_FILE%"
exit /b 0

:fail
echo.
echo Stopped because of the problem above. If it is about CMake or a library, run setup.bat.
pause
exit /b 1
