# Liberty generated_clock groups with an even edges count, fewer than
# three edges, an edge below one, edges that do not increase, or a shifts
# list whose length differs from edges are skipped with a warning.
read_liberty genclk_edges_invalid.lib
read_verilog genclk_edges_invalid.v
link_design genclk_edges_invalid
create_clock -name clk -period 10 [get_ports CLK_IN]
report_clock_properties
