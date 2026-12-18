@echo off
REM ============================================================
REM  Headless build of the Keil(MDK-ARM / AC5) project.
REM  Real toolchain lives in C:\keil5 (MDK Plus 5.34, ARMCC V5.06u7),
REM  NOT C:\Keil_v5 (that one is an MDK-Lite stub without a compiler).
REM  Output: G474\G474.axf and G474\G474.hex
REM ============================================================
set "UV4=C:\keil5\UV4\UV4.exe"
set "PROJ=%~dp0G474.uvprojx"
set "LOG=%~dp0build_ai.log"
if exist "%LOG%" del "%LOG%"
REM UV4 is a GUI-subsystem app -> use start /wait so the build completes before we read the log.
start "" /wait "%UV4%" -j0 -b "%PROJ%" -o "%LOG%"
set "RC=%ERRORLEVEL%"
type "%LOG%"
echo.
echo UV4 exit code: %RC%   (0=OK, 1=warnings only, 2+=errors)
