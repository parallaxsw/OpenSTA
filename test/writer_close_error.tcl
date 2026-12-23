# Small plain and gzip outputs fail when the stream is flushed on close.
source helpers.tcl
read_liberty ../examples/nangate45_slow.lib.gz
read_verilog ../examples/example1.v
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
  set output [make_result_file writer_close_error.$suffix]
  file link -symbolic $output /dev/full
  set rc [catch {{*}$cmd $output} message]
  file delete $output

  set expected "Error: cannot write file $output: No space left on device."
  if {$rc != 1 || $message ne $expected} {
    puts "$cmd $suffix: expected catch=1 <$expected>, got catch=$rc <$message>"
  } else {
    puts "$cmd $suffix: reported disk full"
  }
}
