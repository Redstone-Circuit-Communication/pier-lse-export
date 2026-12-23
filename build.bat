@echo off
setlocal
cd /d "%~dp0"
set "SIDE=server"
if not "%~2"=="" set "SIDE=%~2"
if not "%SIDE%"=="server" if not "%SIDE%"=="client" exit /b 2
rem Xmake locates the installed MSVC toolset and Windows SDK itself.
if not defined LLVM_BIN for /d %%d in ("D:\Compiler\clang+llvm-*-x86_64-pc-windows-msvc") do set "LLVM_BIN=%%d\bin"
if defined LLVM_BIN set "PATH=%LLVM_BIN%;%PATH%"
if not defined LEVIMC_REPO if exist "..\pier\.xmake\windows\x64\repositories\levimc-repo\packages\l\levilamina\xmake.lua" set "LEVIMC_REPO=%CD%\..\pier\.xmake\windows\x64\repositories\levimc-repo"
if not defined LRC_SDK if exist "build\%SIDE%\LegacyRemoteCall\LegacyRemoteCall.lib" set "LRC_SDK=%CD%\build\%SIDE%\LegacyRemoteCall"
if defined LEVIMC_REPO set REPO_ARG=--levimc_repo="%LEVIMC_REPO%"
if defined LRC_SDK set SDK_ARG=--lrc_sdk="%LRC_SDK%"
xmake f -y -m release -a x64 --toolchain=clang-cl --target_type=%SIDE% %REPO_ARG% %SDK_ARG% || exit /b 1
xmake -y pier-lse-export || exit /b 1
if /i "%~1"=="test" (
    xmake -y bridge-tests || exit /b 1
    xmake run bridge-tests || exit /b 1
)
exit /b 0
