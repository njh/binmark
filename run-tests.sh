#!/bin/bash
#
# Bash script to run all the test cases in the tests directory
#
# .bm     : the input file
# .expect : the expected output file (binary)
# .result : the output of running the text locally
# .error  : the expected error message, only for tests that should fail
#

totalcount=0
failcount=0
errorcount=0

for filepath in tests/*.bm
do
  filename=${filepath##*/}
  testname=${filename%.*}
  expectedfile="tests/$testname.expect"
  resultfile="tests/$testname.result"
  errorfile="tests/$testname.error"

  ((totalcount++))
  echo "Testing: $testname"
  error=$(./binmark -x $filepath 2>&1 >$resultfile)
  status=$?

  if [ -f "$errorfile" ]; then
      # It should have failed with the expected error message
      if [ $status -eq 0 ] || [ "$error" != "$(cat $errorfile)" ]; then
          echo "status=$status error='$error'"
          echo " => Failed"
          ((failcount++))
          continue
      fi
  elif [ $status -ne 0 ]; then
      echo "$error"
      echo " => Error"
      ((errorcount++))
      continue
  fi

  # Now compare the results
  cmp $expectedfile $resultfile
  if [ $? -eq 0 ]; then
      echo " => OK"
  else
      echo " => Failed"
      ((failcount++))
  fi
done

# Check that an unreadable input file gives the expected error message,
# no output and a non-zero exit status, in every output mode
test_unreadable() {
  local testname="$1" filepath="$2" expectederror="$3"
  local mode output error status

  for mode in b c x; do
      ((totalcount++))
      echo "Testing: $testname (-$mode)"

      output=$(./binmark -$mode "$filepath" 2>/dev/null)
      status=$?
      error=$(./binmark -$mode "$filepath" 2>&1 >/dev/null)

      if [ $status -ne 0 ] && [ -z "$output" ] && [ "$error" = "$expectederror" ]; then
          echo " => OK"
      else
          echo "status=$status output='$output' error='$error'"
          echo " => Failed"
          ((failcount++))
      fi
  done
}

test_unreadable "input_is_directory" "tests" "Failed to read input file: Is a directory"
test_unreadable "input_missing" "tests/does_not_exist.bm" "Failed to open input file: No such file or directory"

# Check that failing to write the output gives a non-zero exit status, by closing stdout
for mode in b c x; do
    ((totalcount++))
    echo "Testing: output_closed (-$mode)"
    if ./binmark -$mode tests/string.bm 2>/dev/null >&-; then
        echo " => Failed"
        ((failcount++))
    else
        echo " => OK"
    fi
done

# Check the layout of the C data structure format
((totalcount++))
echo "Testing: c_format"
if ./binmark -c tests/mqtt_publish.bm | cmp tests/mqtt_publish.expect-c -; then
    echo " => OK"
else
    echo " => Failed"
    ((failcount++))
fi

# Check that the C data structure format has the right bytes when there are a lot of them
((totalcount++))
echo "Testing: c_format_large"
large_input() {
  for ((i=0; i<5000; i++)); do printf '%02x ' $((i % 251)); done
}
if cmp <(large_input | tr -d ' ') <(large_input | ./binmark -c /dev/stdin | grep -o '0x[0-9a-f]*' | sed 's/0x//' | tr -d '\n'); then
    echo " => OK"
else
    echo " => Failed"
    ((failcount++))
fi

echo
echo "Tests: $totalcount, Failures: $failcount, Errors: $errorcount"

if [ $totalcount -lt 1 ] || [ $failcount -gt 0 ] || [ $errorcount -gt 0 ]; then
    exit -1
fi

