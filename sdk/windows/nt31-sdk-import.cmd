@echo off
rem Imports the Microsoft Windows NT 3.1 SDK into this installation; see
rem share\nt31\sdk-import\nt31_sdk_import.py. It uses the embeddable Python
rem of the package (python\python.exe), or else Python 3 of the system
rem (the launcher py.exe or python.exe in PATH).
setlocal
set "NT31_PREFIX=%~dp0.."
set "NT31_IMPORT=%NT31_PREFIX%\share\nt31\sdk-import\nt31_sdk_import.py"
if exist "%NT31_PREFIX%\python\python.exe" (
  "%NT31_PREFIX%\python\python.exe" "%NT31_IMPORT%" --prefix "%NT31_PREFIX%" %*
  exit /b %errorlevel%
)
where py >nul 2>nul
if not errorlevel 1 (
  py -3 "%NT31_IMPORT%" --prefix "%NT31_PREFIX%" %*
  exit /b %errorlevel%
)
where python >nul 2>nul
if not errorlevel 1 (
  python "%NT31_IMPORT%" --prefix "%NT31_PREFIX%" %*
  exit /b %errorlevel%
)
echo nt31-sdk-import: Python 3 was not found. Install it from https://www.python.org and run this command again.
exit /b 1
