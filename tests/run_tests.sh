#!/bin/bash

# Test script for Gitlet

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Test counter
TESTS_PASSED=0
TESTS_FAILED=0

# Function to run a test
run_test() {
    local test_name=$1
    local test_command=$2
    
    echo -e "${YELLOW}Running: ${test_name}${NC}"
    
    if eval "$test_command"; then
        echo -e "${GREEN}✓ PASSED: ${test_name}${NC}"
        ((TESTS_PASSED++))
    else
        echo -e "${RED}✗ FAILED: ${test_name}${NC}"
        ((TESTS_FAILED++))
    fi
    echo ""
}

# Create a temporary test directory
TEST_DIR=$(mktemp -d)
cd "$TEST_DIR"

echo "Test directory: $TEST_DIR"
echo ""

# Test 1: Initialize repository
run_test "Initialize repository" "../bin/gitlet init"

# Test 2: Check .gitlet directory exists
run_test "Check .gitlet directory exists" "[ -d .gitlet ]"

# Test 3: Create a test file
echo "Hello, Gitlet!" > test.txt

# Test 4: Add file to staging area
run_test "Add file to staging area" "../bin/gitlet add test.txt"

# Test 5: Check file is staged
run_test "Check file is in staging area" "[ -f .gitlet/staging/test.txt ]"

# Test 6: Commit changes
run_test "Commit changes" "../bin/gitlet commit 'Initial commit'"

# Test 7: Check commit was created
run_test "Check commit was created" "[ -d .gitlet/commits ]"

# Test 8: Create another file
echo "Second file" > second.txt

# Test 9: Add second file
run_test "Add second file" "../bin/gitlet add second.txt"

# Test 10: Commit second file
run_test "Commit second file" "../bin/gitlet commit 'Add second file'"

# Test 11: Modify first file
echo "Modified content" > test.txt

# Test 12: Add modified file
run_test "Add modified file" "../bin/gitlet add test.txt"

# Test 13: Commit modification
run_test "Commit modification" "../bin/gitlet commit 'Modify test.txt'"

# Test 14: Create a branch
run_test "Create branch" "../bin/gitlet branch feature"

# Test 15: Check branch exists
run_test "Check branch exists" "[ -f .gitlet/refs/heads/feature ]"

# Test 16: Checkout branch
run_test "Checkout branch" "../bin/gitlet checkout feature"

# Test 17: Create file in branch
echo "Branch file" > branch.txt

# Test 18: Add file in branch
run_test "Add file in branch" "../bin/gitlet add branch.txt"

# Test 19: Commit in branch
run_test "Commit in branch" "../bin/gitlet commit 'Add branch file'"

# Test 20: Checkout master
run_test "Checkout master" "../bin/gitlet checkout master"

# Test 21: Check branch file doesn't exist in master
run_test "Check branch file doesn't exist in master" "[ ! -f branch.txt ]"

# Test 22: Check log works
run_test "Check log command works" "../bin/gitlet log > /dev/null"

# Test 23: Check status works
run_test "Check status command works" "../bin/gitlet status > /dev/null"

# Cleanup
cd -
rm -rf "$TEST_DIR"

# Print summary
echo "=========================================="
echo "Test Summary:"
echo -e "${GREEN}Passed: $TESTS_PASSED${NC}"
echo -e "${RED}Failed: $TESTS_FAILED${NC}"
echo "=========================================="

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "${GREEN}All tests passed!${NC}"
    exit 0
else
    echo -e "${RED}Some tests failed!${NC}"
    exit 1
fi