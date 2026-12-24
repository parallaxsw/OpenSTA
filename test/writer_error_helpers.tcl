source helpers.tcl

proc run_writer_error_test {test inject} {
  set output [make_result_file $test.sdc]
  set trace [make_result_file $test.trace]

  # Fill the zlib buffer before close. Pass the path as a quoted Tcl word.
  set script [list set output $output]
  append script {
    read_liberty ../examples/nangate45_slow.lib.gz
    read_verilog ../examples/example1.v
    link_design top
    for {set i 1} {$i <= 512} {incr i} {
      create_clock -name virtual_clk_$i -period $i
    }
    puts [catch {write_sdc -no_timestamp $output} message]
    puts [string map [list $output [file tail $output]] $message]
  }
  set result [exec strace -o $trace -P $output -e trace=write,close {*}$inject \
                  [info nameofexecutable] -no_init -no_splash -exit /dev/stdin << $script]

  set stream [open $trace r]
  set log [read $stream]
  close $stream
  if {![regexp -line -indices {^write\(.* = -1 ENOSPC .*\(INJECTED\)} $log failure]} {
    error "$test: missing injected ENOSPC"
  }
  # A small output could trigger the injected write only during close.
  set remaining [string range $log [lindex $failure 1]+1 end]
  if {![regexp -line -indices {^write\(.* = [1-9][0-9]*$} $remaining success]} {
    error "$test: no successful write after ENOSPC"
  }
  set remaining [string range $remaining [lindex $success 1]+1 end]
  if {[lsearch -glob $inject "inject=close:*"] >= 0} {
    if {![regexp -line {^close\(.* = -1 EIO .*\(INJECTED\)} $remaining]} {
      error "$test: missing injected EIO on close after successful write"
    }
  } elseif {![regexp -line {^close\(.* = 0$} $remaining]} {
    error "$test: missing successful close after successful write"
  }

  puts $result
}
