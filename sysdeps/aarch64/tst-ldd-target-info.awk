BEGIN {
  bti = ARGV[1] == "yes"
  pac = ARGV[2] == "yes"
  gcs = ARGV[3] == "yes"
  ARGC = 1
}
/tst-ldd-target-info-bti.so/ {
  found_bti = 1
}
/tst-ldd-target-info-pac.so/ {
  found_pac = 1
}
/tst-ldd-target-info-gcs.so/ {
  found_gcs = 1
}
/tst-ldd-target-info-pac.so/ && !/: pac/ {
  print "Error: expected `pac` after `tst-ldd-target-info-pac.so`"
  failed = 1
}/tst-ldd-target-info-bti.so/ && !/: bti$/ {
  print "Error: expected `bti` after `tst-ldd-target-info-bti.so`"
  failed = 1
}
/tst-ldd-target-info-gcs.so/ && !/: gcs/ {
  print "Error: expected `gcs` after `tst-ldd-target-info-gcs.so`"
  failed = 1
}
/^.*libc[.]so[.]6 \(.*\).*/ {
  has_libc = 1
  prop_libc = $0
  if (prop_libc ~ /: /) {
    sub(/^.*: /, "", prop_libc)
  } else {
    prop_libc = ""
  }
}
/tst-ldd-target-info-none.so/ {
  none = 1
  prop_none = $0
  sub(/^.*tst-ldd-target-info-none.so \(.*\)/, "", prop_none)
}
/^.*\/elf\/tst-ldd-target-info \(.*\).*/ {
  has_main = 1
  prop_main = $0
  if (prop_main ~ /: /) {
    sub(/^.*: /, "", prop_main)
  } else {
    prop_main = ""
  }
}
END {
  if (!has_main) {
    print "Error: expected main program in the output"
    failed = 1
  }
  if (bti && !found_bti) {
    print "Error: expected `tst-ldd-target-info-bti.so` module"
    failed = 1
  }
  if (pac && !found_pac) {
    print "Error: expected `tst-ldd-target-info-pac.so` module"
    failed = 1
  }
  if (gcs && !found_gcs) {
    print "Error: expected `tst-ldd-target-info-gcs.so` module"
    failed = 1
  }
  if (!has_libc) {
    print "Error: expected `libc.so.6` module"
    failed = 1
  }
  if (prop_main != prop_libc) {
    printf "`%s`\n", prop_main
    printf "`%s`\n", prop_libc
    print "Error: expected same properties in main program and libc.so"
    failed = 1
  }
  if (found_pac && prop_main !~ /pac/) {
    print "Error: expected pac in main program properties"
    failed = 1
  }
  if (found_bti && prop_main !~ /bti/) {
    print "Error: expected bti in main program properties"
    failed = 1
  }
  if (found_gcs && prop_main !~ /gcs/) {
    print "Error: expected gcs in main program properties"
    failed = 1
  }
  if (!none || prop_none != "") {
    print "Error: expected `tst-ldd-target-info-none.so` with no properties"
    failed = 1
  }
  exit failed
}
