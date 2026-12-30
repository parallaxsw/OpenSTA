# report_dcalc with the ccs_ceff delay calculator
read_liberty asap7_small.lib.gz
read_verilog reg1_asap7.v
link_design top
create_clock -name clk -period 500 {clk1 clk2 clk3}
set_input_transition 10 {in1 in2 clk1 clk2 clk3}
read_spef reg1_asap7.spef
set_delay_calculator ccs_ceff
report_dcalc -from u1/A -to u1/Y
