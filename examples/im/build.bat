@echo off

taskkill /IM app.exe /F

set LIBS=-lkernel32 -luser32 -ladvapi32 -lgdi32 -lshell32 -lcomdlg32

clang -g -o app.exe app.c pal.c %LIBS%

raddbg --ipc run
