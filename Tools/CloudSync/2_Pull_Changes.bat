@echo off
setlocal
title Nagara - Pull Changes from Cloud (GitHub)

:: Resolve repo root (two levels up from Tools\CloudSync\)
for %%I in ("%~dp0..\..") do set "REPO_DIR=%%~fI"

if not exist "%REPO_DIR%\.git" (
    echo [ERROR] Git repository not found at "%REPO_DIR%".
    pause
    exit /b 1
)

cd /d "%REPO_DIR%"

for /f "delims=" %%b in ('git branch --show-current') do set "BRANCH=%%b"
if "%BRANCH%"=="" (
    echo [ERROR] Could not detect current Git branch.
    pause
    exit /b 1
)

echo ============================================
echo  Nagara Cloud Sync - PULL CHANGES
echo  Repo:   %REPO_DIR%
echo  Branch: %BRANCH%
echo ============================================
echo.

git status --porcelain > "%TEMP%\nagara_git_status.tmp"
for %%A in ("%TEMP%\nagara_git_status.tmp") do set "HAS_CHANGES=%%~zA"
del "%TEMP%\nagara_git_status.tmp" >nul 2>&1

if not "%HAS_CHANGES%"=="0" (
    echo [WARNING] You have uncommitted changes in %REPO_DIR%:
    git status --short
    echo.
    echo Please run 1_Push_Changes.bat first (or commit/stash them)
    echo so pulling does not overwrite your edits.
    pause
    exit /b 1
)

echo [1/3] Fetching latest from origin...
git fetch origin
if errorlevel 1 (
    echo [ERROR] Fetch failed. Check your internet connection or GitHub login.
    pause
    exit /b 1
)

echo [2/3] Pulling branch %BRANCH%...
git pull --ff-only origin "%BRANCH%"
if errorlevel 1 (
    echo.
    echo [ERROR] Fast-forward pull failed (branches may have diverged).
    echo         Resolve manually with: git pull --rebase origin %BRANCH%
    pause
    exit /b 1
)

echo [3/3] Downloading any updated LFS binary assets...
git lfs pull
if errorlevel 1 (
    echo [ERROR] git lfs pull failed.
    pause
    exit /b 1
)

echo.
echo [SUCCESS] %REPO_DIR% is now up to date!
echo.
pause
