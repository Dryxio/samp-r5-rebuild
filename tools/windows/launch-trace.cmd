@echo off
set "SERVER=%~1"
if not defined SERVER set "SERVER=127.0.0.1:7777"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0launch_samp.ps1" -Mode trace -Server "%SERVER%"
if errorlevel 1 pause
