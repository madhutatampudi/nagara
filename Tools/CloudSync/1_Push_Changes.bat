@echo off
setlocal
title Nagara - Push Changes to Cloud (GitHub)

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
echo  Nagara Cloud Sync - PUSH CHANGES
echo  Repo:   %REPO_DIR%
echo  Branch: %BRANCH%
echo ============================================
echo.

git lfs install >nul 2>&1

echo [1/3] Checking for changes...
git status --short
git add -A

git diff --cached --quiet
if %errorlevel% equ 0 (
    echo No new changes to commit.
) else (
    for /f "delims=" %%t in ('powershell -NoProfile -Command "Get-Date -Format yyyy-MM-dd_HH-mm-ss"') do set "TS=%%t"
    echo [2/3] Committing changes...
    git commit -m "Sync from %COMPUTERNAME% (%TS%)"
    if errorlevel 1 (
        echo [ERROR] Commit failed.
        pause
        exit /b 1
    )
)

echo [3/3] Pushing commits and LFS assets to origin/%BRANCH%...
git push -u origin "%BRANCH%"
if errorlevel 1 (
    echo.
    echo [ERROR] Push failed. If newer commits exist on origin,
    echo         run 2_Pull_Changes.bat first, then try again.
    pause
    exit /b 1
)

echo.
echo [SUCCESS] All edits pushed to origin/%BRANCH%!
echo.
pause
