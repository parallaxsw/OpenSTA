# set_disable_timing on a hierarchical pin does not outlive reading the design again.
read_liberty asap7_small.lib.gz
read_verilog port_delay_hier_pin.v
link_design top
create_clock -name clk -period 1000
set_input_delay -clock clk 100 [get_ports a]
set_output_delay -clock clk 200 [get_ports z1]
# Disables the wire from leaf pin sub1/u1/Y to port z1.
set_disable_timing [get_pins sub1/out1]
report_checks -to z1
read_verilog port_delay_hier_pin.v
link_design top
create_clock -name clk -period 1000
set_input_delay -clock clk 100 [get_ports a]
set_output_delay -clock clk 200 [get_ports z1]
report_checks -to z1
