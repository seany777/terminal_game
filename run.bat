@echo off
cd /d "%~dp0"
"%WINDIR%\System32\conhost.exe" -ForceNoHandoff -- cmd.exe /k ".\main.exe"