@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Compile one C benchmark with MergeNew disabled.
rem Every generated file stays below csourcetest\result\nomerge.

if "%~1"=="" goto :usage
if "%~2"=="" goto :usage

set "script_dir=%~dp0"
set "input=%~f1"
set "result_dir=%script_dir%result\nomerge"
set "output=%result_dir%\%~nx2"
set "temp_prefix=%result_dir%\temp_%~n2_%RANDOM%_"
set "i=0"

if not exist "%input%" (
    echo Input file not found: "%input%"
    exit /b 1
)

if not exist "%result_dir%" (
    mkdir "%result_dir%"
    if errorlevel 1 (
        echo Failed to create result directory: "%result_dir%"
        exit /b 1
    )
)

pushd "%script_dir%"
if errorlevel 1 (
    echo Failed to enter script directory: "%script_dir%"
    exit /b 1
)

set "passes=mem2reg simplifycfg loop-simplify fix-irreducible loop-rotate gvn structurizecfg"
set "late_passes=dce sccp helloworld"

echo [clang] "%input%"
clang -emit-llvm -S "%input%" -o "!temp_prefix!0.ll"
if errorlevel 1 goto :failed

python "%script_dir%parseintrinsics.py" -o "!temp_prefix!0.ll" "!temp_prefix!0.ll"
if errorlevel 1 goto :failed

for %%p in (%passes%) do (
    set /a next=!i!+1
    echo [opt] %%p
    opt -passes=%%p "!temp_prefix!!i!.ll" -S -o "!temp_prefix!!next!.ll"
    if errorlevel 1 goto :failed
    set "i=!next!"
)

powershell -NoProfile -Command "(Get-Content -LiteralPath \"!temp_prefix!!i!.ll\") -replace '\bptr noundef\b', 'ptr noalias' | Set-Content -LiteralPath \"!temp_prefix!!i!.ll\" -Encoding ascii"
if errorlevel 1 goto :failed

for %%p in (%late_passes%) do (
    set /a next=!i!+1
    echo [opt] %%p
    opt -passes=%%p "!temp_prefix!!i!.ll" -S -o "!temp_prefix!!next!.ll"
    if errorlevel 1 goto :failed
    set "i=!next!"
)

copy /y "!temp_prefix!!i!.ll" "%output%" >nul
if errorlevel 1 goto :failed

python "%script_dir%parseconst.py" "%output%" "%output%"
if errorlevel 1 goto :failed

"%script_dir%postprocessing.exe" --infile "%output%" --merge close --literal-gen open
if errorlevel 1 goto :failed

call :cleanup
popd
echo All passes finished. MergeNew: close
echo Results: "%result_dir%"
exit /b 0

:failed
set "failure_code=%errorlevel%"
if "%failure_code%"=="0" set "failure_code=1"
call :cleanup
popd
echo Pipeline failed for "%input%" with exit code %failure_code%.
exit /b %failure_code%

:cleanup
del /q "!temp_prefix!*.ll" >nul 2>&1
exit /b 0

:usage
echo Usage: %~nx0 input.c output.ll
echo Example: %~nx0 atax.c atax.ll
echo Results are written below "%~dp0result\nomerge".
exit /b 1
