# Register outputs without a function get the default input activity
# (0.1 transitions per cycle, duty 0.5), like other functionless outputs.
# r3/SO has a function only in the test_cell of a register with its own ff.
read_liberty power_unannotated_output.lib
read_verilog power_unannotated_output.v
link_design top
create_clock -name clk -period 10 [get_ports clk]
set_power_activity -input_ports {d a} -activity 0.4 -duty 0.25
foreach pin {r1/Z u1/Y r1/QM r1/Q r2/Q r3/SO} {
  puts "$pin [get_property [get_pins $pin] activity]"
}
