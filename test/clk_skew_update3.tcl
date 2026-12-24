# Clock skew after the clock slew changes.
read_liberty nangate45_small.lib.gz
read_verilog clk_skew_update.v
link_design top
create_clock -name clk -period 10 clk
set_propagated_clock clk
report_clock_skew > /dev/null
set_input_transition 1 clk
report_clock_skew -digits 3
