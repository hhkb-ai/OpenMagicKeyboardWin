@echo off
setlocal
cd /d "%~dp0"
set "drv=..\..\driver\OpenMagicKeyboardA2450Filter"
if not exist bin mkdir bin
cl /nologo /utf-8 /W4 /WX /std:c11 /I. /I"%drv%" /Fobin\ /Febin\test.exe test.c "%drv%\ReportTransform.c" || exit /b 1
bin\test.exe
