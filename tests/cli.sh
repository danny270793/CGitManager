#!/bin/sh
# Command line tests. Usage: sh tests/cli.sh <program> <version>
program=$1
version=$2
failures=0
root=$(mktemp -d)

# expect <exit code> <text in the output> <arguments...>
expect() {
    code=$1
    text=$2
    shift 2
    output=$("$program" "$@" 2>&1)
    actual=$?
    if [ "$actual" -ne "$code" ] || ! printf '%s' "$output" | grep -qF -- "$text"; then
        echo "FAIL: $* (exit $actual): $output"
        failures=1
    fi
}

git init -q "$root/repo"

expect 1 "missing arguments"
expect 0 "Usage of git-manager" help
expect 0 "git-manager $version" version
expect 1 "too many arguments" version extra
expect 1 "exactly one <path>" lookup
expect 0 "Usage: git-manager lookup <path>" lookup --help
expect 0 "Usage: git-manager version" version --help
expect 0 "Usage: git-manager help" help --help
expect 1 "invalid action" nope --help
expect 1 "invalid action" nope
expect 1 "unable to check" lookup "$root/missing"
expect 0 "NOTHING_TO_COMMIT" lookup "$root"

rm -rf "$root"
[ "$failures" -eq 0 ] && echo "all command line tests passed"
exit "$failures"
