@echo off
setlocal
title Nagara - First Time Coreframe Setup

set "TARGET_DIR=N:\Game"
set "REPO_URL=https://github.com/madhutatampudi/nagara.git"
set "BRANCH=hill-city"

echo ============================================
echo  Nagara - First Time Coreframe Setup
echo  Target: %TARGET_DIR%
echo  Branch: %BRANCH%
echo ============================================
echo.

if not exist "N:\" (
    echo [ERROR] Drive N:\ was not found.
    echo         Make sure Coreframe's persistent Datalake drive is mounted at N:\
    echo         or edit TARGET_DIR in this script.
    pause
    exit /b 1
)

if exist "%TARGET_DIR%\.git" (
    echo [INFO] Repository already exists at "%TARGET_DIR%".
    echo        Use 2_Pull_Changes.bat instead.
    pause
    exit /b 0
)

echo [1/3] Enabling Git LFS...
git lfs install
if errorlevel 1 (
    echo [ERROR] git lfs install failed. Make sure Git + Git LFS are installed.
    pause
    exit /b 1
)

echo [2/3] Cloning %REPO_URL% into %TARGET_DIR%...
git clone -b "%BRANCH%" "%REPO_URL%" "%TARGET_DIR%"
if errorlevel 1 (
    echo [ERROR] Clone failed. Check GitHub login/credentials.
    pause
    exit /b 1
)

echo [3/3] Downloading LFS binary assets...
cd /d "%TARGET_DIR%"
git lfs pull

echo.
echo [SUCCESS] Nagara is ready on Coreframe at %TARGET_DIR%!
echo           Next time, just double-click:
echo           - Tools\CloudSync\2_Pull_Changes.bat (when starting a session)
echo           - Tools\CloudSync\1_Push_Changes.bat (before closing Coreframe)
echo.
pause
