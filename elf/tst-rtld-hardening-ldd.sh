#!/bin/sh
# Test that ldd can report programs refused by the hardening tunables.
# Copyright (C) 2026-2027 Free Software Foundation, Inc.
# This file is part of the GNU C Library.

# The GNU C Library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.

# The GNU C Library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.

# You should have received a copy of the GNU Lesser General Public
# License along with the GNU C Library; if not, see
# <https://www.gnu.org/licenses/>.

# ldd first runs ld.so --verify, which must accept a program (exit status 0)
# or a shared object (exit status 2) even if a hardening tunable refuses it,
# and then traces it, which must fail with the error message of the tunable.

set -e

rtld_prefix=$1
test_wrapper_env=$2
run_program_env=$3
shift 3

result=0

while test $# -ge 3; do
  tunable=$1
  message=$2
  object=$3
  shift 3

  echo "# verify $object with $tunable"
  ${test_wrapper_env} ${run_program_env} GLIBC_TUNABLES=$tunable \
    ${rtld_prefix} --verify $object 2>&1 && rc=0 || rc=$?
  echo "# exit status $rc"
  test $rc -eq 0 || test $rc -eq 2 || result=1

  echo "# trace $object with $tunable"
  output=$(${test_wrapper_env} ${run_program_env} GLIBC_TUNABLES=$tunable \
    LD_TRACE_LOADED_OBJECTS=1 ${rtld_prefix} $object 2>&1) && rc=0 || rc=$?
  echo "$output"
  echo "# exit status $rc"
  test $rc -eq 127 || result=1
  case $output in
    *"$message"*) ;;
    *) echo "error: no '$message' in output"; result=1 ;;
  esac
done

exit $result
