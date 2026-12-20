@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "mode="
if /i "%~1"=="--verify" set "mode=--verify"
wsl.exe -d Ubuntu --exec /bin/bash ./run.sh %mode%
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" pause
exit /b %rc%
