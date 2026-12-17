@echo off
setlocal
if not exist out\launcher mkdir out\launcher
rc /nologo /fo out\launcher\launcher.res tools\pc\launcher.rc || exit /b 1
clang-cl /nologo /EHsc /MT /O2 /std:c++20 /clang:-march=x86-64 /clang:-mxsave /ILostOdysseyRecomp tools\pc\launcher.cpp /Foout\launcher\launcher.obj /Feout\launcher\LostOdysseyRecomp.exe /link out\launcher\launcher.res user32.lib shell32.lib /SUBSYSTEM:WINDOWS
exit /b %errorlevel%
