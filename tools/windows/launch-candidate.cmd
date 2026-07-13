@echo off
set "SERVER=%~1"
if not defined SERVER set "SERVER=rp.valrisegaming.com:7777"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0launch_samp.ps1" -Mode candidate -Server "%SERVER%"
if errorlevel 1 pause
