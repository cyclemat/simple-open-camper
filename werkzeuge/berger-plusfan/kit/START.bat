@echo off
rem Berger Plus Fan - Funk-Assistent starten / start the radio assistant
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0assistent.ps1"
