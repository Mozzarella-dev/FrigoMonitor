@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++17 /EHsc /Zp1 /O2 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /I stub /I ..\FrigoMonitor prova.cpp /Fe:prova.exe && prova.exe
