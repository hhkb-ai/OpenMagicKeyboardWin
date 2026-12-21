@echo off
setlocal
cd /d "%~dp0"
if not exist bin mkdir bin
cl /nologo /utf-8 /std:c++17 /DUNICODE /D_UNICODE /W4 /O1 /GL /Gy /Gw /Zc:inline /MT /GS /guard:cf /EHsc /Fo:bin\lite.obj /Fe:bin\OpenMagicLite.exe lite.cpp /link /SUBSYSTEM:WINDOWS /DYNAMICBASE /NXCOMPAT /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'" /OPT:REF /OPT:ICF /guard:cf /LTCG /Brepro /NODEFAULTLIB:libucrt.lib ucrt.lib
