@echo off
setlocal
cd /d "%~dp0"
set "REV=eae12d9a112486ec0f689c77dd0f9745ce99e96e"
if exist sdk\.git goto check
if exist sdk exit /b 1
git init -q sdk || exit /b 1
git -C sdk remote add origin https://github.com/TGP482/Xbox360XEXRecomp.git || exit /b 1
:check
git -C sdk rev-parse --verify HEAD >nul 2>nul && goto version
git -C sdk fetch --depth=1 origin %REV% || exit /b 1
git -C sdk checkout --detach FETCH_HEAD || exit /b 1
:version
for /f %%V in ('git -C sdk rev-parse HEAD') do set "CURRENT=%%V"
if not "%CURRENT%"=="%REV%" (
    echo Expected SDK revision %REV%. Back up and move the existing sdk directory.
    exit /b 1
)
for %%F in (config\*.patch) do (
    git -C sdk apply --reverse --check "%%~fF" 2>nul || git -C sdk apply "%%~fF" || exit /b 1
)
exit /b 0
