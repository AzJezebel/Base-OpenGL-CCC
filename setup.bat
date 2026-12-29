@echo off
setlocal
cd /d "%~dp0" || exit /b 1

echo ============================================================
echo   BaseOpenGL CCC - setup for Visual Studio 2022
echo ============================================================
echo.

rem ---- 1. Required tools ------------------------------------------------
set "MISSING="

where git >nul 2>nul
if errorlevel 1 (
	echo [MISSING] Git is not in your PATH.
	echo           Download it here: https://git-scm.com/download/win
	set "MISSING=1"
) else (
	echo [OK] Git
)

where cmake >nul 2>nul
if errorlevel 1 (
	echo [MISSING] CMake is not in your PATH.
	echo           Download it here: https://cmake.org/download/  ^(3.22 or newer^)
	set "MISSING=1"
) else (
	echo [OK] CMake
)

set "VSPATH="
set "VSINSTALLER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if exist "%VSINSTALLER%\vswhere.exe" (
	pushd "%VSINSTALLER%"
	for /f "usebackq delims=" %%i in (`.\vswhere.exe -latest -products * -version "[17.0,18.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
	popd
)
if defined VSPATH (
	echo [OK] Visual Studio 2022 with C++
) else (
	echo [MISSING] Visual Studio 2022 with "Desktop development with C++".
	echo           Download it here: https://visualstudio.microsoft.com/
	set "MISSING=1"
)

if defined MISSING (
	echo.
	echo Install what is missing, open a new terminal, then run setup.bat again.
	goto :fail
)

rem ---- 2. Moved or renamed folder ---------------------------------------
rem CMake stores absolute paths in build, so it must be recreated after a move.
if not exist "build\CMakeCache.txt" goto :downloads
set "HERE=%CD:\=/%"
findstr /i /x /c:"CMAKE_HOME_DIRECTORY:INTERNAL=%HERE%" "build\CMakeCache.txt" >nul 2>nul
if not errorlevel 1 goto :downloads

echo.
echo The project folder was moved or renamed, so its "build" folder is outdated.
echo It only contains generated files and downloaded libraries, no code of yours.
choice /c YN /m "Delete it and create it again"
if errorlevel 2 goto :cancel
rmdir /s /q "build"
if exist "build" (
	echo Could not delete it completely. Close Visual Studio and try again.
	goto :fail
)

rem ---- 3. Downloads -----------------------------------------------------
:downloads
echo.
if exist "build\_deps\stb-src\.git" (
	echo Libraries are already downloaded.
) else (
	echo These libraries will be downloaded from GitHub into build\_deps:
	echo    - GLFW        window and input
	echo    - GLM         maths
	echo    - Assimp      model loading ^(the biggest one^)
	echo    - Dear ImGui  debug panel
	echo    - stb         image loading
	echo    - json        scene files
	echo.
	choice /c YN /m "Download them now"
	if errorlevel 2 goto :cancel
)

rem ---- 4. Generate and build --------------------------------------------
echo.
echo Generating the Visual Studio solution...
cmake --preset vs2022
if errorlevel 1 goto :fail

echo.
echo Building Debug. The first build also compiles Assimp, so it takes a few minutes...
cmake --build --preset debug --parallel
if errorlevel 1 goto :fail

echo.
echo ============================================================
echo   Done. Solution: build\BaseOpenGL CCC.sln
echo         Program:  bin\Debug\BaseOpenGL CCC.exe
echo ============================================================
choice /c YN /m "Open the solution in Visual Studio"
if errorlevel 2 goto :end
start "" "build\BaseOpenGL CCC.sln"
goto :end

:cancel
echo Nothing was changed.
goto :end

:fail
echo.
echo Setup stopped because of the problem above.
pause
exit /b 1

:end
endlocal
