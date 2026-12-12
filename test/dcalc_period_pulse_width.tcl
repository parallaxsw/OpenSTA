# Check period and low pulse width on one pin before and after slew changes.
read_liberty dcalc_period_pulse_width.lib
read_verilog dcalc_period_pulse_width.v
link_design top

proc check_limits {pin_name period width} {
  set pin [get_pins $pin_name]
  set limits {}
  foreach edge [get_timing_edges -from $pin -to $pin] {
    foreach arc [$edge timing_arcs] {
      set values [$edge arc_delay_strings $arc 0 3]
      lappend limits [list [$edge role] [$arc from_edge_name] {*}$values]
    }
  }
  set p [format %.3f $period]
  set w [format %.3f $width]
  set expected [list [list period rise $p $p] [list width fall $w $w]]
  if {[lsort $limits] ne $expected} {
    puts stderr "$pin_name expected $expected, found [lsort $limits]"
    exit 1
  }
}

set_input_transition 10 [get_ports clk]
check_limits u/CLK 90 30
check_limits peer/CLK 90 30

set_assigned_transition -rise 20 [get_pins u/CLK]
check_limits u/CLK 120 30

set_assigned_transition -fall 30 [get_pins u/CLK]
check_limits u/CLK 120 70
check_limits peer/CLK 90 30
puts "Same-pin PERIOD and WIDTH match the reference slews."
