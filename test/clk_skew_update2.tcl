# Clock skew after set_clock_latency and a timing update.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog clk_skew_update.v
link_design top
create_clock -name clk -period 10 clk
set_propagated_clock clk
report_clock_skew > /dev/null
set_clock_latency -source 1 clk
report_worst_slack
report_clock_skew
