@echo off
setlocal
set "ROOT=%~dp0.."
for %%I in ("%ROOT%") do set "ROOT=%%~fI"
pushd "%ROOT%"

echo Mass Effect donor audit
echo Repository: %ROOT%
echo.

if not exist "%ROOT%\tools\audit_donor.py" (
    echo ERROR: tools\audit_donor.py not found. Run this file from a complete repository checkout.
    goto :failed
)

set "APK=%ROOT%\MASS-EFFECT-APK-1.0.58.apk"
set "ASSETS=%ROOT%\assets.zip"

if not exist "%APK%" (
    echo ERROR: APK not found:
    echo   %APK%
    echo.
    echo Put MASS-EFFECT-APK-1.0.58.apk in the repository root,
    echo or edit the APK path in tools\audit_donor_windows.bat.
    echo.
    dir /b "%ROOT%\*.apk" 2>nul
    goto :failed
)

if not exist "%ASSETS%" (
    echo ERROR: assets.zip not found:
    echo   %ASSETS%
    echo.
    echo Put assets.zip in the repository root,
    echo or edit the ASSETS path in tools\audit_donor_windows.bat.
    echo.
    dir /b "%ROOT%\*.zip" 2>nul
    goto :failed
)

where py >nul 2>nul
if not errorlevel 1 (
    py -3 "%ROOT%\tools\audit_donor.py" --apk "%APK%" --assets "%ASSETS%" > "%ROOT%\donor-audit.txt" 2>&1
) else (
    python "%ROOT%\tools\audit_donor.py" --apk "%APK%" --assets "%ASSETS%" > "%ROOT%\donor-audit.txt" 2>&1
)
set "RC=%ERRORLEVEL%"

echo.
echo ================= AUDIT RESULT =================
if exist "%ROOT%\donor-audit.txt" type "%ROOT%\donor-audit.txt"
echo.
echo Exit code: %RC%
echo Report: %ROOT%\donor-audit.txt
popd
echo.
pause
exit /b %RC%

:failed
popd
echo.
pause
exit /b 2
