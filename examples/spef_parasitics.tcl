# delay calc with spef parasitics
read_liberty nangate45_small.lib.gz
read_verilog reg1_nangate45.v
link_design top
read_spef reg1_nangate45.dspef
create_clock -name clk -period 10 {clk1 clk2 clk3}
set_input_delay -clock clk 0 {in1 in2}
report_checks
