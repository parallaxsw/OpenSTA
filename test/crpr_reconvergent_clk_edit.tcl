# worst slack after netlist edits of reconvergent clock paths
read_liberty asap7_small.lib.gz
read_liberty asap7_seq.lib.gz
read_verilog crpr_reconvergent_clk_edit.v
link_design top
create_clock -name clk -period 200 clk
set_propagated_clock clk
set_timing_derate -early 0.5
set_timing_derate -late 1.5
set_assigned_delay -cell -from bx1/A -to bx1/Y 50
set_assigned_delay -cell -from by1/A -to by1/Y 50
set_assigned_delay -cell -from g1/A -to g1/Y 10
set_assigned_delay -cell -from g1/B -to g1/Y 10
report_worst_slack -min
set_assigned_delay -cell -from by1/A -to by1/Y 48 -max
set_assigned_delay -cell -from by1/A -to by1/Y 52 -min
# latch deleted between clock and data arrival searches
report_clock_skew
delete_instance l1
report_worst_slack -min
# and after all arrivals are invalid
set_assigned_delay -cell -from by1/A -to by1/Y 49 -max
report_clock_skew
set_timing_derate -late 1.6
delete_instance l2
report_worst_slack -min
# clock path that is not the earliest or latest removed
disconnect_pin y1 g1/B
report_worst_slack -min
report_checks -path_delay min -format end
