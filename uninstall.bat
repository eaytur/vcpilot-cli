@echo off
rem Stops the agent and removes everything that install.bat and the agent added.
setlocal
set "target=%LOCALAPPDATA%\Programs\vcpilot"
set "data=%LOCALAPPDATA%\vcpilot"

if exist "%target%\vcpilot-agent.exe" start "" /wait "%target%\vcpilot-agent.exe" --quit
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v vcpilot /f >nul 2>&1
del /q "%target%\vcpilot.exe" "%target%\vcpilot-agent.exe" 2>nul
if exist "%target%" rmdir "%target%"
del /q "%data%\agent.log" "%data%\brightness.txt" 2>nul
if exist "%data%" rmdir "%data%"
echo Removed
