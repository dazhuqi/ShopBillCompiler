#!/usr/bin/env bash

# Check that the compiler path was provided.
if [ "$#" -lt 1 ]; then
    echo "Usage: bash tests/run.sh <compiler-path>"
    exit 1
fi

COMPILER="$1"

# Check that the compiler exists.
if [ ! -f "$COMPILER" ]; then
    echo "ERROR: Compiler not found: $COMPILER"
    exit 1
fi

# Find the tests/cases folder relative to this script.
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
CASES_DIR="$SCRIPT_DIR/cases"

if [ ! -d "$CASES_DIR" ]; then
    echo "ERROR: Test cases folder not found: $CASES_DIR"
    exit 1
fi

# Count test results.
PASS=0
FAIL=0
TOTAL=0

echo "========================================"
echo " ShopBill Compiler Test Runner"
echo "========================================"
echo "Compiler: $COMPILER"
echo ""

# Run every .sb test file.
for INPUT in "$CASES_DIR"/*.sb; do

    # Check whether any test files exist.
    if [ ! -f "$INPUT" ]; then
        continue
    fi

    TOTAL=$((TOTAL + 1))

    # Get the test name and expected output filename.
    NAME="$(basename "$INPUT" .sb)"
    EXPECTED="$CASES_DIR/$NAME.expected"
    ACTUAL="$CASES_DIR/$NAME.actual"

    # Check that the expected file exists.
    if [ ! -f "$EXPECTED" ]; then
        echo "FAIL: $NAME (expected file missing)"
        FAIL=$((FAIL + 1))
        continue
    fi

    # Run the compiler.
    # Exit code 1 is normal for programs containing errors.
    "$COMPILER" "$INPUT" > "$ACTUAL" 2>&1
    COMPILER_EXIT=$?

    # Determine the expected compiler exit code.
    if grep -q "Result: COMPILATION SUCCESSFUL" "$EXPECTED"; then
        EXPECTED_EXIT=0
    else
        EXPECTED_EXIT=1
    fi

    # Compare actual output with expected output.
    DIFF_OUTPUT="$(diff -u --strip-trailing-cr "$EXPECTED" "$ACTUAL" 2>&1)"
    DIFF_EXIT=$?

    # Check both output and exit code.
    if [ "$DIFF_EXIT" -eq 0 ] && [ "$COMPILER_EXIT" -eq "$EXPECTED_EXIT" ]; then
        echo "PASS: $NAME"
        PASS=$((PASS + 1))
    else
        echo "FAIL: $NAME"
        FAIL=$((FAIL + 1))

        if [ "$DIFF_EXIT" -ne 0 ]; then
            echo "$DIFF_OUTPUT"
        fi

        if [ "$COMPILER_EXIT" -ne "$EXPECTED_EXIT" ]; then
            echo "Expected exit code: $EXPECTED_EXIT"
            echo "Actual exit code:   $COMPILER_EXIT"
        fi

        echo ""
    fi

    # Remove temporary output file.
    rm -f "$ACTUAL"

done

# Print final results.
echo "========================================"
echo " Test Results"
echo "========================================"
echo "Total: $TOTAL"
echo "PASS:  $PASS"
echo "FAIL:  $FAIL"
echo "========================================"

# Fail if no tests were found or any test failed.
if [ "$TOTAL" -eq 0 ] || [ "$FAIL" -gt 0 ]; then
    exit 1
fi

exit 0
