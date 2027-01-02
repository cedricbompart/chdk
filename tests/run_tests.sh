#!/usr/bin/env bash
# Run test_*.elf binaries under QEMU and print a compact results table.
# Failure output is shown after the table; exit status is non-zero on failure.

set -u

QEMU=${QEMU:?QEMU not set}
QEMU_FLAGS=${QEMU_FLAGS:-}
QEMU_CPU=${QEMU_CPU:-}
QEMU_TIMEOUT=${QEMU_TIMEOUT:-30}
PLATFORM=${PLATFORM:-}
PLATFORMSUB=${PLATFORMSUB:-}

if [ $# -eq 0 ]; then
    echo "No tests for ${PLATFORM}-${PLATFORMSUB}"
    exit 0
fi

tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT

rows="$tmpdir/rows.tsv"
failures="$tmpdir/failures.txt"
: > "$rows"
: > "$failures"

overall=0

qemu_args=()
if [ -n "$QEMU_FLAGS" ]; then
    # QEMU_FLAGS is intentionally word-split (e.g. "-B 0x40000000").
    # shellcheck disable=SC2206
    qemu_args=($QEMU_FLAGS)
fi
if [ -n "$QEMU_CPU" ]; then
    qemu_args+=(-cpu "$QEMU_CPU")
fi
timeout_cmd=()
if command -v timeout >/dev/null 2>&1; then
    timeout_cmd=(timeout "$QEMU_TIMEOUT")
fi

for elf in "$@"; do
    out="$tmpdir/$(basename "$elf").out"
    elf_rows="$tmpdir/$(basename "$elf").tsv"

    "${timeout_cmd[@]}" "$QEMU" "${qemu_args[@]}" "$elf" >"$out" 2>&1
    rc=$?

    awk -F: '$4 == "PASS" || $4 == "FAIL" || $4 == "IGNORE" {
        print $1 "\t" $3 "\t" $4
    }' "$out" > "$elf_rows"

    if [ ! -s "$elf_rows" ]; then
        printf '%s\t%s\t%s\n' "$elf" "<no test result reported>" "FAIL" > "$elf_rows"
    fi

    cat "$elf_rows" >> "$rows"

    if [ "$rc" -ne 0 ] || grep -q $'\tFAIL$' "$elf_rows"; then
        overall=1
        {
            echo "--- $elf (exit $rc) ---"
            cat "$out"
            echo
        } >> "$failures"
    fi
done

echo "=== Host tests: ${PLATFORM}-${PLATFORMSUB} ==="

awk -F '\t' -v show_details="$overall" '
{
    file[NR] = $1
    test[NR] = $2
    result[NR] = $3

    if (length($1) > fw) fw = length($1)
    if (length($2) > tw) tw = length($2)

    if (!($1 in file_order)) {
        file_order[$1] = ++file_count
        files[file_count] = $1
    }
    file_tests[$1]++

    if ($3 == "FAIL") {
        failed++
        file_failed[$1]++
    } else if ($3 == "IGNORE") {
        ignored++
        file_ignored[$1]++
    } else {
        passed++
        file_passed[$1]++
    }
}
END {
    for (i = 0; i < fw; i++) fsep = fsep "-"
    for (i = 0; i < tw; i++) tsep = tsep "-"

    sw = (fw < 5 ? 5 : fw)
    w_tests = length("TESTS")
    w_passed = length("PASSED")
    w_failed = length("FAILED")
    w_ignored = length("IGNORED")

    if (length(NR) > w_tests) w_tests = length(NR)
    if (length(passed) > w_passed) w_passed = length(passed)
    if (length(failed) > w_failed) w_failed = length(failed)
    if (length(ignored) > w_ignored) w_ignored = length(ignored)

    for (i = 1; i <= file_count; i++) {
        f = files[i]
        if (length(file_tests[f]) > w_tests) w_tests = length(file_tests[f])
        if (length(file_passed[f] + 0) > w_passed) w_passed = length(file_passed[f] + 0)
        if (length(file_failed[f] + 0) > w_failed) w_failed = length(file_failed[f] + 0)
        if (length(file_ignored[f] + 0) > w_ignored) w_ignored = length(file_ignored[f] + 0)
    }

    for (i = 0; i < sw; i++) sfsep = sfsep "-"
    for (i = 0; i < w_tests; i++) stsep = stsep "-"
    for (i = 0; i < w_passed; i++) spsep = spsep "-"
    for (i = 0; i < w_failed; i++) sfailsep = sfailsep "-"
    for (i = 0; i < w_ignored; i++) sisep = sisep "-"

    if (show_details != 0) {
        printf "%-*s  %-*s  %s\n", fw, "TEST FILE", tw, "TEST", "RESULT"
        printf "%s  %s  %s\n", fsep, tsep, "------"
        for (i = 1; i <= NR; i++)
            printf "%-*s  %-*s  %s\n", fw, file[i], tw, test[i], result[i]
        printf "%s  %s  %s\n\n", fsep, tsep, "------"
    }

    printf "%-*s  %*s  %*s  %*s  %*s\n",
        sw, "TEST FILE", w_tests, "TESTS", w_passed, "PASSED",
        w_failed, "FAILED", w_ignored, "IGNORED"
    printf "%s  %s  %s  %s  %s\n", sfsep, stsep, spsep, sfailsep, sisep
    for (i = 1; i <= file_count; i++) {
        f = files[i]
        printf "%-*s  %*d  %*d  %*d  %*d\n",
            sw, f, w_tests, file_tests[f], w_passed, file_passed[f] + 0,
            w_failed, file_failed[f] + 0, w_ignored, file_ignored[f] + 0
    }
    printf "%s  %s  %s  %s  %s\n", sfsep, stsep, spsep, sfailsep, sisep
    printf "%-*s  %*d  %*d  %*d  %*d\n",
        sw, "TOTAL", w_tests, NR, w_passed, passed, w_failed, failed,
        w_ignored, ignored
}' "$rows"

if [ "$overall" -ne 0 ]; then
    echo
    echo "=== Failure details ==="
    cat "$failures"
    exit 1
fi
