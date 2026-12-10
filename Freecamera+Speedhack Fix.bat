@echo off
setlocal

set "TARGET_DIR=third_party\aurora"
set "PATCH_FILE=%~dp0patches\gxaura_only.patch"
set "GIT_PATCH_FILE=patches/gxaura_only.patch"

if not exist "%TARGET_DIR%" (
    echo [ERROR] "%TARGET_DIR%" not found.
    goto :end_err
)

if not exist "%PATCH_FILE%" (
    echo [ERROR] Patch file not found at "%PATCH_FILE%".
    goto :end_err
)

git -C "%TARGET_DIR%" apply --reverse --check "%PATCH_FILE%" >nul 2>&1
if %errorlevel% equ 0 (
    echo [OK] GXAurora patch is already applied. Skipping.
    goto :end_ok
)

git -C "%TARGET_DIR%" apply --check "%PATCH_FILE%"
if %errorlevel% neq 0 (
    echo [ERROR] GXAurora patch cannot be applied cleanly.
    goto :end_err
)

git -C "%TARGET_DIR%" apply "%PATCH_FILE%"
if %errorlevel% neq 0 (
    echo [ERROR] Failed to apply GXAurora patch.
    goto :end_err
}

echo [SUCCESS] GXAurora patch applied!

:end_ok
endlocal
exit /b 0

:end_err
endlocal
exit /b 1