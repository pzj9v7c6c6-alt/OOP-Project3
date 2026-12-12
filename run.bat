@echo off
setlocal
cd /d "%~dp0"
title Board Game Suite

echo.
echo   Board Game Suite
echo   ----------------
echo.

where dotnet >nul 2>&1
if errorlevel 1 goto :nodotnet

REM ---- 1. find Visual Studio's C++ compiler ---------------------------
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :novs

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto :novs
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1

REM ---- 2. build the game engine (C++ -> GameEngine.dll) ---------------
echo   Building the game engine...
pushd engine
cl /nologo /LD /O2 /std:c++17 /EHsc /D_CRT_SECURE_NO_WARNINGS /I. NativeExports.cpp core\GameCatalog.cpp games\memory\Memory_XO_Board.cpp games\numerical\Numerical_Game.cpp games\pyramid\Pyramid_XO_Game.cpp games\fourbyfour\Four_XO_Game.cpp games\four\FourInARow_Game.cpp games\obstacles\Obstacles_Game.cpp /link /OUT:..\server\GameEngine.dll > "..\engine-build.log" 2>&1
set "CLERR=%ERRORLEVEL%"
del *.obj *.lib *.exp >nul 2>&1
popd

if not "%CLERR%"=="0" goto :buildfail
if not exist "server\GameEngine.dll" goto :buildfail
echo   Engine ready.
echo.

REM ---- 3. open the public link window ---------------------------------
echo   Opening the public link window...
start "XO - Public Link" cmd /k "%~dp0link.bat"
timeout /t 3 >nul
echo   The other window carries the link you send your friend.
echo.

REM ---- 4. run the web server ------------------------------------------
cd server
dotnet run -c Release
goto :eof

:novs
echo   Visual Studio with the C++ tools was not found.
echo   Open the Visual Studio Installer and add "Desktop development with C++".
echo.
pause
goto :eof

:buildfail
echo   The game engine did not build. The details are in engine-build.log
echo.
pause
goto :eof

:nodotnet
echo   The .NET 8 SDK was not found.
echo   Install it from https://dotnet.microsoft.com/download and run this file again.
echo.
pause
goto :eof
