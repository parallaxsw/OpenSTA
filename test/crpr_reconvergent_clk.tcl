# crpr with a clock that reconverges after the common pin
read_liberty asap7_small.lib.gz
read_verilog crpr_reconvergent_clk.v
link_design top
create_clock -name clk -period 200 clk
set_propagated_clock clk
set_timing_derate -early 0.8
set_timing_derate -late 1.2
report_checks -path_delay min -from r1/CLK -format full_clock_expanded
report_checks -path_delay max -from r1/CLK -format full_clock_expanded
