#!/bin/sh
# tests/run_tests.sh: ECE 361, Fall 2026, Project 23: Grain dryer
# Runs the unit tests, then every scenario in scenarios/ against its expected
# output, using the sanitizer builds. Ends with one line: the number of tests
# that passed and failed. Exits 1 if any failed.
# Usage (from project/): sh tests/run_tests.sh   (make test does this)

pass=0
fail=0

# unit tests: their last line is "unit: P passed, F failed"
./tests/test_units > tests/unit.out 2>&1
grep '^FAIL' tests/unit.out
upass=$(tail -n 1 tests/unit.out | awk '{print $2}')
ufail=$(tail -n 1 tests/unit.out | awk '{print $4}')
if [ -z "$upass" ] || [ -z "$ufail" ]; then   # crashed before its summary
    echo "FAIL unit tests did not finish:"
    cat tests/unit.out
    ufail=1
    upass=0
fi
pass=$((pass + upass))
fail=$((fail + ufail))
rm -f tests/unit.out

# scenario tests: scenarios/NN_name.txt against scenarios/NN_name.expected;
# a scenario whose name contains "report" is run with --report
for scen in scenarios/*.txt; do
    expected="${scen%.txt}.expected"
    if [ ! -f "$expected" ]; then
        echo "FAIL $scen: no $expected"
        fail=$((fail + 1))
        continue
    fi
    case "$scen" in
        *report*) ./dryer_san "$scen" --report > tests/actual.out 2>&1 ;;
        *)        ./dryer_san "$scen"          > tests/actual.out 2>&1 ;;
    esac
    if diff "$expected" tests/actual.out > tests/diff.out; then
        pass=$((pass + 1))
    else
        echo "FAIL $scen: output differs from $expected"
        head -n 10 tests/diff.out
        fail=$((fail + 1))
    fi
done
rm -f tests/actual.out tests/diff.out

echo "$pass tests passed, $fail tests failed"
[ "$fail" -eq 0 ]
