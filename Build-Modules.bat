@echo off
setlocal
chcp 65001 >nul
pushd "%~dp0" || exit /b 1
py -3 -c "import sys; sys.exit(sys.version_info[:2] < (3,9))" >nul 2>&1
if errorlevel 1 (
  python -B -X utf8 tools\build_release.py
) else (
  py -3 -B -X utf8 tools\build_release.py
)
set "rc=%errorlevel%"
if "%rc%"=="0" echo 直下に module.json、dist に ZIP と QR 画像を作成しました。
popd
if /i not "%~1"=="--no-pause" pause
exit /b %rc%
