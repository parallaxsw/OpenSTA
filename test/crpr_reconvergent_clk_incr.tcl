# worst slack after a change in a clock path that is not the earliest or latest
read_liberty asap7_small.lib.gz
read_verilog crpr_reconvergent_clk_incr.v
link_design top
create_clock -name clk -period 200 clk
set_propagated_clock clk
set_timing_derate -early 0.8
set_timing_derate -late 1.2
set_assigned_delay -cell -from bx3/A -to bx3/Y 30
set_assigned_delay -cell -from bz1/A -to bz1/Y 4
report_worst_slack -min
report_tns -min
set_assigned_delay -cell -from by1/A -to by1/Y 28
report_worst_slack -min
report_tns -min
report_checks -path_delay min -format end
