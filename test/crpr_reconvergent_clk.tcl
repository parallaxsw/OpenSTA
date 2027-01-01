# crpr with a clock that reconverges after the common pin
read_liberty asap7_small.lib.gz
read_verilog crpr_reconvergent_clk.v
link_design top
create_clock -name clk -period 200 clk
create_generated_clock -name div -source clk -divide_by 2 r3/Q
set_propagated_clock [all_clocks]
set_timing_derate -early 0.8
set_timing_derate -late 1.2
report_checks -path_delay min -from r1/CLK -to r2/D -format full_clock_expanded
report_checks -path_delay max -from r1/CLK -to r2/D -format full_clock_expanded
report_checks -path_delay max -from r4/CLK -to r5/D -format full_clock_expanded
# generated clock at the gate where the clock reconverges
create_generated_clock -name gclk -source clk -divide_by 1 g1/Y
set_propagated_clock gclk
report_checks -path_delay min -from r1/CLK -to r2/D -format full_clock_expanded
