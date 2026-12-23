# Liberty generated_clock groups with edges that are not integers are skipped.
read_liberty genclk_fractional_edges.lib
read_verilog genclk_fractional_edges.v
link_design genclk_fractional_edges
create_clock -name clk -period 10 [get_ports CLK_IN]
report_clock_properties
