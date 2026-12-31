#!/usr/bin/env bats
#
# Tests for the binmark command line tool
#
# There is a test for each of the .bm files in the fixtures directory:
#
# .bm     : the input file
# .expect : the expected output, in hexadecimal
# .error  : the expected error message, only for tests that should fail
#

# This version added bats_test_function
bats_require_minimum_version 1.11.0

BINMARK="$BATS_TEST_DIRNAME/../binmark"
FIXTURES="$BATS_TEST_DIRNAME/fixtures"

setup() {
  cd "$FIXTURES" || return
}

check_file() {
  local name="$1" status=0
  local output="$BATS_TEST_TMPDIR/output" error="$BATS_TEST_TMPDIR/error"

  "$BINMARK" -x "$name.bm" >"$output" 2>"$error" || status=$?

  if [ -f "$name.error" ]; then
    diff "$name.error" "$error"
    [ "$status" -eq 1 ]
  else
    diff /dev/null "$error"
    [ "$status" -eq 0 ]
  fi

  diff "$name.expect" "$output"
}

for file in "$FIXTURES"/*.bm; do
  name=$(basename "$file" .bm)
  bats_test_function --description "$name" -- check_file "$name"
done


# An unreadable input file should give an error message and no output
check_unreadable() {
  run --separate-stderr "$BINMARK" "$1" "$2"
  [ "$status" -eq 1 ]
  [ -z "$output" ]
  [ "$stderr" = "$3" ]
}

# Failing to write the output should give an error message
check_output_closed() {
  run with_output_closed "$BINMARK" "$1" string.bm
  [ "$status" -eq 1 ]
  [[ "$output" == "Failed to write output: "* ]]
}

# It should stop when writing fails, instead of parsing the rest of the input
check_output_closed_large() {
  # Too big for the output buffer, so the invalid character should never be reached
  awk 'BEGIN { for (i = 0; i < 300000; i++) print "41"; print "G" }' >"$BATS_TEST_TMPDIR/large.bm"
  run with_output_closed "$BINMARK" "$1" "$BATS_TEST_TMPDIR/large.bm"
  [ "$status" -eq 1 ]
  [ "${#lines[@]}" -eq 1 ]
  [[ "$output" == "Failed to write output: "* ]]
}

with_output_closed() {
  "$@" >&-
}

for mode in -b -c -x; do
  bats_test_function --description "input_is_directory ($mode)" -- \
    check_unreadable $mode . "Failed to read input file: Is a directory"
  bats_test_function --description "input_missing ($mode)" -- \
    check_unreadable $mode does_not_exist.bm "Failed to open input file: No such file or directory"
  bats_test_function --description "output_closed ($mode)" -- \
    check_output_closed $mode
  bats_test_function --description "output_closed_large ($mode)" -- \
    check_output_closed_large $mode
done


@test "c_format" {
  "$BINMARK" -c mqtt_publish.bm >"$BATS_TEST_TMPDIR/output"
  diff mqtt_publish.expect-c "$BATS_TEST_TMPDIR/output"
}

@test "c_format_large" {
  # One byte per line, so that diff can show which ones are wrong
  awk 'BEGIN { for (i = 0; i < 5000; i++) printf "%02x\n", i % 251 }' >"$BATS_TEST_TMPDIR/large.bm"
  "$BINMARK" -c "$BATS_TEST_TMPDIR/large.bm" >"$BATS_TEST_TMPDIR/output"
  grep -o '0x[0-9a-f]*' "$BATS_TEST_TMPDIR/output" | sed 's/0x//' | diff "$BATS_TEST_TMPDIR/large.bm" -
}
