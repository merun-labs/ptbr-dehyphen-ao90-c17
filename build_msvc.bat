@echo off
cl /nologo /O2 /std:c17 /W4 /WX /fp:precise /c src/dehyphen_ao90_tu.c /Fo:tu.obj
if errorlevel 1 exit /b 1
cl /nologo /O2 /std:c17 /W4 /WX /fp:precise src/bench_dehyphen.c tu.obj /Fe:bench_dehyphen.exe
if errorlevel 1 exit /b 1
python verify_dehyphen_z3.py
if errorlevel 1 exit /b 1
bench_dehyphen.exe
