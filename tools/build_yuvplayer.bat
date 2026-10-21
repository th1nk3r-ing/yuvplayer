@echo off
setlocal EnableExtensions

rem Build yuvplayer.sln (Win32) with MSBuild.
rem Usage: build_yuvplayer.bat [Debug|Release]
rem The solution is resolved relative to this script: ..\yuvplayer.sln

set "MSBUILD=C:\Program Files\Microsoft Visual Studio\18\Insiders\MSBuild\Current\Bin\MSBuild.exe"
for %%I in ("%~dp0..\yuvplayer.sln") do set "SLN=%%~fI"
set "LOG=%TEMP%\yuvplayer_build.log"

set "CFG=%~1"
if "%CFG%"=="" set "CFG=Debug"
if /i not "%CFG%"=="Debug" if /i not "%CFG%"=="Release" (
    echo [build] invalid configuration: %CFG% ^(expected Debug or Release^)
    set "RC=2"
    goto :end
)

if not exist "%MSBUILD%" (
    echo [build] MSBuild not found: %MSBUILD%
    set "RC=2"
    goto :end
)
if not exist "%SLN%" (
    echo [build] solution not found: %SLN%
    set "RC=2"
    goto :end
)

echo [build] config=%CFG% platform=Win32
echo [build] sln=%SLN%
echo [build] log=%LOG%

"%MSBUILD%" "%SLN%" /t:Build /p:Configuration=%CFG% /p:Platform=Win32 /m /nologo /v:n /flp:LogFile=%LOG%;Encoding=UTF-8;Verbosity=normal
set "RC=%ERRORLEVEL%"

echo [build] MSBuild exit code: %RC%

:end
pause
exit /b %RC%
