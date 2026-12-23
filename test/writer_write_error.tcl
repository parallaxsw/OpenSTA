# Keep the first write error even if closing the stream also fails.
source helpers.tcl
foreach scenario {write_error write_close_error} {
  set output [make_result_file writer_write_error.$scenario.sdc]
  set trace [make_result_file writer_write_error.$scenario.trace]

  set inject {-e inject=write:error=ENOSPC:when=1}
  if {$scenario eq "write_close_error"} {
    lappend inject -e inject=close:error=EIO:when=1
  }

  # Fill the zlib buffer before close. Pass the path as a quoted Tcl word.
  set script [list set output $output]
  append script {
    read_liberty ../examples/nangate45_slow.lib.gz
    read_verilog ../examples/example1.v
    link_design top
    for {set i 1} {$i <= 512} {incr i} {
      create_clock -name virtual_clk_$i -period $i
    }
    set rc [catch {write_sdc -no_timestamp $output} message]
    puts [list $rc $message]
  }
  set result [exec strace -o $trace -P $output -e trace=write,close {*}$inject \
                  [info nameofexecutable] -no_init -no_splash -exit /dev/stdin << $script]

  set stream [open $trace r]
  set log [read $stream]
  close $stream
  if {![regexp -line -indices {^write\(.* = -1 ENOSPC .*\(INJECTED\)} $log failure]} {
    error "$scenario: missing injected ENOSPC"
  }
  # A small output could trigger the injected write only during close.
  set remaining [string range $log [lindex $failure 1]+1 end]
  if {![regexp -line -indices {^write\(.* = [1-9][0-9]*$} $remaining success]} {
    error "$scenario: no successful write after ENOSPC"
  }
  set remaining [string range $remaining [lindex $success 1]+1 end]
  if {$scenario eq "write_close_error"} {
    if {![regexp -line {^close\(.* = -1 EIO .*\(INJECTED\)} $remaining]} {
      error "$scenario: missing injected EIO on close after successful write"
    }
  } elseif {![regexp -line {^close\(.* = 0$} $remaining]} {
    error "$scenario: missing successful close after successful write"
  }

  set expected [list 1 "Error: cannot write file $output: No space left on device."]
  if {$result ne $expected} {
    error "$scenario: write_sdc expected <$expected>, got <$result>"
  }
  puts "$scenario: write_sdc reported the first write failure"
}
