@echo off
setlocal
python "%~dp0reaper_loom.py" %*
exit /b %ERRORLEVEL%
