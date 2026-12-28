@echo off
setlocal DisableDelayedExpansion
set "PIO_EXE="
set "ERRORLEVEL="
set "PIN=6.1.19"
if defined PLATFORMIO_CORE_DIR call :probe "%PLATFORMIO_CORE_DIR%\penv\Scripts\pio.exe"
if not defined PIO_EXE call :probe "%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
if not defined PIO_EXE (
    >&2 echo No managed PlatformIO Core %PIN% installation found.
    exit /b 1
)
>&2 echo PlatformIO executable: "%PIO_EXE%" ^(version %PIN%^)
"%PIO_EXE%" %*
exit /b %ERRORLEVEL%

:probe
if not exist "%~1" (
    >&2 echo PlatformIO executable missing: "%~1"
    exit /b 0
)
set "FOUND="
"%~1" --version >nul 2>nul
if errorlevel 1 (
    >&2 echo PlatformIO failed probe at "%~1"
    exit /b 0
)
for /f "delims=" %%V in ('""%~1" --version" 2^>nul') do set "FOUND=%%V"
if "%FOUND%"=="PlatformIO Core, version %PIN%" (
    set "PIO_EXE=%~1"
    exit /b 0
)
>&2 echo PlatformIO version mismatch at "%~1": "%FOUND%"
exit /b 0
