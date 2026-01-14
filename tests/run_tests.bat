@echo off
setlocal enabledelayedexpansion

REM Test script for Gitlet (Windows version)

set TESTS_PASSED=0
set TESTS_FAILED=0

REM Create a temporary test directory
set TEST_DIR=%TEMP%\gitlet_test_%RANDOM%
mkdir "%TEST_DIR%"
cd /d "%TEST_DIR%"

echo Test directory: %TEST_DIR%
echo.

REM Test 1: Initialize repository
call :run_test "Initialize repository" "..\bin\gitlet.exe init"

REM Test 2: Check .gitlet directory exists
call :run_test "Check .gitlet directory exists" "if exist .gitlet (exit /b 0) else (exit /b 1)"

REM Test 3: Create a test file
echo Hello, Gitlet! > test.txt

REM Test 4: Add file to staging area
call :run_test "Add file to staging area" "..\bin\gitlet.exe add test.txt"

REM Test 5: Check file is staged
call :run_test "Check file is in staging area" "if exist .gitlet\staging\test.txt (exit /b 0) else (exit /b 1)"

REM Test 6: Commit changes
call :run_test "Commit changes" "..\bin\gitlet.exe commit \"Initial commit\""

REM Test 7: Check commit was created
call :run_test "Check commit was created" "if exist .gitlet\commits (exit /b 0) else (exit /b 1)"

REM Test 8: Create another file
echo Second file > second.txt

REM Test 9: Add second file
call :run_test "Add second file" "..\bin\gitlet.exe add second.txt"

REM Test 10: Commit second file
call :run_test "Commit second file" "..\bin\gitlet.exe commit \"Add second file\""

REM Test 11: Modify first file
echo Modified content > test.txt

REM Test 12: Add modified file
call :run_test "Add modified file" "..\bin\gitlet.exe add test.txt"

REM Test 13: Commit modification
call :run_test "Commit modification" "..\bin\gitlet.exe commit \"Modify test.txt\""

REM Test 14: Create a branch
call :run_test "Create branch" "..\bin\gitlet.exe branch feature"

REM Test 15: Check branch exists
call :run_test "Check branch exists" "if exist .gitlet\refs\heads\feature (exit /b 0) else (exit /b 1)"

REM Test 16: Checkout branch
call :run_test "Checkout branch" "..\bin\gitlet.exe checkout feature"

REM Test 17: Create file in branch
echo Branch file > branch.txt

REM Test 18: Add file in branch
call :run_test "Add file in branch" "..\bin\gitlet.exe add branch.txt"

REM Test 19: Commit in branch
call :run_test "Commit in branch" "..\bin\gitlet.exe commit \"Add branch file\""

REM Test 20: Checkout master
call :run_test "Checkout master" "..\bin\gitlet.exe checkout master"

REM Test 21: Check branch file doesn't exist in master
call :run_test "Check branch file doesn't exist in master" "if not exist branch.txt (exit /b 0) else (exit /b 1)"

REM Test 22: Check log works
call :run_test "Check log command works" "..\bin\gitlet.exe log > nul"

REM Test 23: Check status works
call :run_test "Check status command works" "..\bin\gitlet.exe status > nul"

REM Cleanup
cd /d "%~dp0"
rmdir /s /q "%TEST_DIR%"

REM Print summary
echo ==========================================
echo Test Summary:
echo Passed: %TESTS_PASSED%
echo Failed: %TESTS_FAILED%
echo ==========================================

if %TESTS_FAILED% equ 0 (
    echo All tests passed!
    exit /b 0
) else (
    echo Some tests failed!
    exit /b 1
)

goto :eof

:run_test
set test_name=%~1
set test_command=%~2

echo Running: %test_name%

%test_command% >nul 2>&1
if !errorlevel! equ 0 (
    echo [PASS] %test_name%
    set /a TESTS_PASSED+=1
) else (
    echo [FAIL] %test_name%
    set /a TESTS_FAILED+=1
)
echo.

exit /b 0