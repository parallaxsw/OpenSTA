# Clock skew after set_timing_derate.
read_liberty asap7_small.lib.gz
read_verilog reg1_asap7.v
link_design top
read_spef reg1_asap7.spef
create_clock -name clk -period 500 {clk1 clk2 clk3}
set_propagated_clock clk
report_clock_skew > /dev/null
set_timing_derate -late 1.5
report_clock_skew
