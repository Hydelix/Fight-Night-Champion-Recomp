@echo off
setlocal
cd /d "%~dp0"
node prepare.cjs || exit /b 1
call sdk-setup.cmd || exit /b 1
where cl.exe >nul 2>nul || (echo Open the x64 Native Tools Command Prompt for VS 2022. & exit /b 1)
for %%P in (clang.exe clang++.exe lld-link.exe cmake.exe ninja.exe) do where %%P >nul || exit /b 1
cmake --preset release -DGAME_XEX=default.xex || exit /b 1
cmake --build --preset release --target FIGHTNIGHTCHAMPION_code --parallel 4 || exit /b 1
if not exist out\build\release\settings.toml copy config\rx580-profile.txt out\build\release\settings.toml >nul
echo Ready. Run play.cmd
