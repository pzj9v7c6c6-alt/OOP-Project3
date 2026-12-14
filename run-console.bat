@echo off
setlocal
cd /d "%~dp0"
title XO console

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :novs

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto :novs

call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1

echo   Building ...
cl /nologo /std:c++17 /EHsc /O2 /D_CRT_SECURE_NO_WARNINGS /I. main.cpp games\memory\Memory_XO_Board.cpp games\numerical\Numerical_Game.cpp games\pyramid\Pyramid_XO_Game.cpp games\fourbyfour\Four_XO_Game.cpp games\four\FourInARow_Game.cpp games\obstacles\Obstacles_Game.cpp /Fe:xo-console.exe > build.log 2>&1
set "CLERR=%ERRORLEVEL%"
del *.obj >nul 2>&1

if not "%CLERR%"=="0" goto :fail

if exist "..\server\dic.txt" copy /y "..\server\dic.txt" . >nul

cls
xo-console.exe
echo.
echo   Program finished.
pause
goto :eof

:fail
echo.
echo   Build failed. The details are in build.log
echo.
type build.log
pause
goto :eof

:novs
echo   Visual Studio with the C++ tools was not found.
echo   Open the Visual Studio Installer and add "Desktop development with C++".
pause
