# Small plain and gzip outputs fail when the stream is flushed on close.
source helpers.tcl

set script [list set output_base [make_result_file writer_error_on_close]]
append script {
  read_liberty nangate45_small.lib.gz
  read_verilog reg1_nangate45.v
  link_design top
  create_clock -name clk -period 10 [get_ports {clk1 clk2 clk3}]
  set_input_delay 0 -clock clk [get_ports {in1 in2}]

  foreach {suffix cmd} {
    v      write_verilog
    v.gz   write_verilog
    sdc    write_sdc
    sdc.gz {write_sdc -gzip}
    sdf    write_sdf
    sdf.gz {write_sdf -gzip}
  } {
    set output $output_base.$suffix
    puts [catch {{*}$cmd $output} message]
    file delete $output
    puts [string map [list $output [file tail $output]] $message]
  }
}

# Limit only the child. Ignore SIGXFSZ so the writer sees EFBIG and can report it.
puts [exec /bin/sh -c {trap '' XFSZ && ulimit -f 0 && exec "$@"} sh \
        [info nameofexecutable] -no_init -no_splash -exit /dev/stdin << $script 2>@1]
