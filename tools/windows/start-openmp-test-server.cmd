@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0start_openmp_test_server.ps1"
if errorlevel 1 pause
