# Path exceptions -from/-to lists of pin objects match the same exceptions
# from pin names.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz

proc make_exceptions { pin_names } {
  read_verilog ../examples/example1.v
  link_design top
  create_clock -name clk -period 10 {clk1 clk2 clk3}
  set clk_pins [all_registers -clock_pins]
  set data_pins [all_registers -data_pins]
  set in_port [get_ports in1]
  set clk [get_clocks clk]
  if { $pin_names } {
    set clk_pins [lmap pin $clk_pins { get_full_name $pin }]
    set data_pins [lmap pin $data_pins { get_full_name $pin }]
    set in_port in1
    set clk clk
  }
  report_checks -from $clk_pins -to $data_pins -format end
  set_false_path -from $clk_pins -to $data_pins
  set_multicycle_path 2 -rise_from $clk_pins
  set_max_delay 5 -fall_to $data_pins
  set_min_delay 1 -to $data_pins -rise
  group_path -name regs -from $clk_pins -through u1/Z -to $data_pins
  set_max_delay 7 -from [concat $in_port $clk_pins] -to $data_pins
  set_false_path -hold -from $clk_pins -to [concat $clk $data_pins]

  set sdc_file [make_result_file exception_pin_list.sdc]
  write_sdc -no_timestamp $sdc_file
  set stream [open $sdc_file r]
  set sdc [string map {"\\\n" ""} [read $stream]]
  close $stream
  set exceptions {}
  foreach line [split $sdc "\n"] {
    if { [regexp {^(set_|group_path)} $line] } {
      lappend exceptions [string trim [regsub -all {\s+} $line " "]]
    }
  }
  return $exceptions
}

set pin_exceptions [make_exceptions 0]
puts [join $pin_exceptions "\n"]
set name_exceptions [make_exceptions 1]
if { $name_exceptions == $pin_exceptions } {
  puts "pin name exceptions match"
} else {
  puts [join $name_exceptions "\n"]
}
