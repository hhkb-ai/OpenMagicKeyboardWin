@echo off
setlocal
cd /d "%~dp0"
if not exist bin mkdir bin
cl /nologo /utf-8 /std:c++17 /DUNICODE /D_UNICODE /W3 /O1 /MT /EHsc /Fo:bin\test.obj /Fe:bin\test.exe test.cpp || exit /b 1
bin\test.exe %*
