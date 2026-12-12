@echo off
cd /d "%~dp0"
title XO - Public Link
echo.
echo   ==========================================================
echo    A link will appear below that starts with https://
echo    and ends with .trycloudflare.com
echo.
echo    Send that link to your friend. It works from anywhere,
echo    on any network. Keep this window open while you play.
echo   ==========================================================
echo.
if not exist "cloudflared.exe" (
  echo   Downloading the link tool once, about 20 seconds...
  curl.exe -L --fail -o cloudflared.exe https://github.com/cloudflare/cloudflared/releases/latest/download/cloudflared-windows-amd64.exe
)
if not exist "cloudflared.exe" goto :fail
cloudflared.exe tunnel --url http://localhost:5000 --no-autoupdate
echo.
echo   The link tool stopped. Close this window and run run.bat again.
pause
goto :eof

:fail
echo.
echo   Could not download the link tool. Check your internet and try again.
echo   The game still works on your own wifi: use the address in the main window.
pause
