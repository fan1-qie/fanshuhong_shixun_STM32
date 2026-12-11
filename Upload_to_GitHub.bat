@echo off
rem One-click upload: Demo_Code -> https://github.com/fan1-qie/fanshuhong_shixun_STM32 (branch main)
rem Double-click this file to add, commit and push everything in this folder once.

setlocal
cd /d "%~dp0"
title Upload Demo_Code to GitHub

set "STAMP=%date:~0,4%%date:~5,2%%date:~8,2%-%time:~0,2%%time:~3,2%%time:~6,2%"
set "STAMP=%STAMP: =0%"

echo ==========================================================
echo   One-click upload: Demo_Code  -^>  GitHub / main
echo ==========================================================
echo.

where git >nul 2>nul
if errorlevel 1 (
  echo [ERROR] git.exe was not found in PATH. Install Git for Windows first.
  goto done
)

git rev-parse --is-inside-work-tree >nul 2>nul
if errorlevel 1 (
  echo [ERROR] This folder is not a git repository.
  goto done
)

echo [1/3] Collecting all changes ...
git add -A
if errorlevel 1 (
  echo [ERROR] git add failed.
  goto done
)

git diff --cached --quiet
if errorlevel 1 (
  echo [2/3] Committing changes ...
  git commit -m "Auto upload %STAMP%"
  if errorlevel 1 (
    echo [ERROR] git commit failed.
    goto done
  )
) else (
  echo [2/3] No local changes, nothing to commit.
)

echo [3/3] Pushing to GitHub ...
git push origin main
if errorlevel 1 (
  echo.
  echo [FAILED] Push did not complete.
  echo   If it was rejected, the remote has newer commits. Run this first:
  echo       git pull --rebase origin main
  echo   Also check your network or proxy connection.
  goto done
)

echo.
echo [OK] Upload finished successfully.
echo      https://github.com/fan1-qie/fanshuhong_shixun_STM32

:done
echo.
if /i not "%~1"=="/silent" pause
endlocal
exit /b 0
