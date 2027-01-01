# Report each falling path once when r1 and r2 share an exception state.
read_liberty nangate45_small.lib.gz
read_verilog report_checks_through1.v
link_design top

set sta_crpr_enabled 1
create_clock -name clk -period 1 clk
set_propagated_clock [get_clocks clk]
set_timing_derate -early 0.85
set_false_path -setup -through [get_pins {g1/ZN sink/D}] -rise_to [get_pins sink/D]

report_checks -fall_to sink/D -endpoint_path_count 20 -format summary -digits 4
# Make r3 the worst path so r1 and r2 are both diversion candidates.
set_timing_derate -late 2.0 [get_cells r3]
report_checks -fall_to sink/D -endpoint_path_count 20 -format summary -digits 4 \
  -unique_edges_to_endpoint
report_checks -rise_to sink/D
