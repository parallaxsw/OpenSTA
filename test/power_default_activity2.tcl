# Default input activity when the clock period changes.
read_liberty asap7_small.lib.gz
read_verilog reg1_asap7.v
link_design top
create_clock -name clk -period 500 {clk1 clk2 clk3}
puts [get_property [get_ports in1] activity]
create_clock -name clk -period 1000 {clk1 clk2 clk3}
puts [get_property [get_ports in1] activity]
