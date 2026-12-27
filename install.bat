@echo off
rem Installs the programs from build\Release for the current user, and starts
rem vcpilot-agent.exe now and at every sign-in.
setlocal
set "source=%~dp0build\Release"
set "target=%LOCALAPPDATA%\Programs\vcpilot"

if not exist "%source%\vcpilot-agent.exe" (
    echo Build the programs first, see README.md.
    exit /b 1
)
if exist "%target%\vcpilot-agent.exe" start "" /wait "%target%\vcpilot-agent.exe" --quit
if not exist "%target%" mkdir "%target%"
copy /y "%source%\vcpilot.exe" "%target%" >nul || exit /b 1
copy /y "%source%\vcpilot-agent.exe" "%target%" >nul || exit /b 1
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v vcpilot /d "\"%target%\vcpilot-agent.exe\"" /f >nul || exit /b 1
start "" "%target%\vcpilot-agent.exe"
echo Installed in %target%
