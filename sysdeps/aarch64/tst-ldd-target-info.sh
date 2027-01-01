#!/bin/sh
# Test for ldd --target-info. AArch64 version.
# Copyright (C) 2026-2027 Free Software Foundation, Inc.
# This file is part of the GNU C Library.
#
# The GNU C Library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# The GNU C Library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public
# License along with the GNU C Library; if not, see
# <https://www.gnu.org/licenses/>.

set -e

rtld=$1; shift
test_wrapper_env=$1; shift
run_program_env=$1; shift
library_path=$1; shift
test_program=$1; shift
awk_script=$1; shift

LC_ALL=C
export LC_ALL

output=$(${test_wrapper_env} ${run_program_env} \
  $rtld --library-path "$library_path" --list --target-info ${test_program})

printf "%s\n" "${output}"

printf "%s\n" "${output}" | ${AWK} -f ${awk_script} -- $@
