@echo off
REM ============================================================
REM  Flash G474.hex to the target via ST-Link + STM32CubeProgrammer.
REM  Requires an ST-Link debug probe + the board connected (SWD).
REM  Run ai_build.bat first so G474\G474.hex is up to date.
REM ============================================================
set "CLI=C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
set "HEX=%~dp0G474\G474.hex"
if not exist "%HEX%" (
  echo [ERROR] %HEX% not found - run ai_build.bat first.
  exit /b 1
)
"%CLI%" -c port=SWD mode=UR reset=HWrst -d "%HEX%" -v -rst
echo.
echo Programmer exit code: %ERRORLEVEL%   (0=flashed OK)
