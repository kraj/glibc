BEGIN {
  bti = ARGV[1] == "yes"
  pac = ARGV[2] == "yes"
  gcs = ARGV[3] == "yes"
  ARGC = 1
}

/statically linked/ {
  static_pie = 1
}

/statically linked/ && bti && index($0, "bti") == 0 {
  print "Error: expected `bti` in program properties"
  failed = 1
}

/statically linked/ && pac && index($0, "pac") == 0 {
  print "Error: expected `pac` in program properties"
  failed = 1
}

/statically linked/ && gcs && index($0, "gcs") == 0 {
  print "Error: expected `gcs` in program properties"
  failed = 1
}

END {
  if (!static_pie) {
    print "Error: expected `statically linked`"
    failed = 1
  }
  exit failed
}
