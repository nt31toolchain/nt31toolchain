@echo off
rem Imports the Microsoft Windows NT 3.1 SDK into this installation with the
rem Python of the package; see share\nt31\sdk-import\nt31_sdk_import.py.
rem cmd.exe of Windows NT 3.x keeps %~dp0 as text and has no %*; there
rem %0 must have the directory of this command. It also takes the text
rem between two percent signs on a line as a variable.
setlocal
set NT31_PREFIX=%0\..\..
if "%~dp0"=="~dp0" goto arguments
set NT31_PREFIX=%~dp0..
:arguments
set NT31_ARGUMENTS=
:argument
if [%1]==[] goto run
set NT31_ARGUMENTS=%NT31_ARGUMENTS% %1
shift
goto argument
:run
if not exist "%NT31_PREFIX%\python\python.exe" goto nopython
"%NT31_PREFIX%\python\python.exe" "%NT31_PREFIX%\share\nt31\sdk-import\nt31_sdk_import.py" --prefix "%NT31_PREFIX%" %NT31_ARGUMENTS%
goto end
:nopython
echo nt31-sdk-import: %NT31_PREFIX%\python\python.exe was not found. Start this command with its directory, for example C:\nt31-sdk\bin\nt31-sdk-import.
:end
