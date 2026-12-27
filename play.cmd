@echo off
setlocal
cd /d "%~dp0"
if not exist assets\default.xex goto missing
if not exist out\build\release\FIGHTNIGHTCHAMPION.exe goto missing
if not exist out\build\release\FIGHTNIGHTCHAMPION.dll goto missing
cd out\build\release
start "" "FIGHTNIGHTCHAMPION.exe"
exit /b 0
:missing
echo Read README.md and run build.cmd first.
pause
exit /b 1
