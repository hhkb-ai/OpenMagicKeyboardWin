@echo off
setlocal
cd /d "%~dp0"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "%~dp0Setup.ps1" -Action Install
if errorlevel 1 (
  echo Setup did not complete. See README.txt. The portable EXE is also available.
  pause
)
