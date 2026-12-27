@echo off
setlocal
cd /d "%~dp0.."
call sdk-setup.cmd || exit /b 1
if not exist out mkdir out
clang++.exe -std=c++20 -O2 -I sdk\runtime tests\packed.cpp -o out\packed.exe || exit /b 1
out\packed.exe || exit /b 1
clang++.exe -std=c++20 -O2 -ffunction-sections -I sdk\runtime tests\pool.cpp sdk\runtime\kernel\objects.cpp sdk\runtime\kernel\memory.cpp -Xlinker /OPT:REF -o out\pool.exe || exit /b 1
out\pool.exe
