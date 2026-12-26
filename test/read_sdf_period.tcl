# Match PERIOD by condition and edge and ignore an unmatched check.
read_liberty sdf_period_modes.lib
read_verilog sdf_period_modes.v
link_design top
create_clock -name clk -period 800 [get_ports CLK]
set_input_transition 20 [get_ports {CLK D SETN EN}]
read_sdf read_sdf_period.sdf
set_input_transition 31 [get_ports CLK]
set_case_analysis 1 [get_ports EN]
set_case_analysis 0 [get_ports D]
report_check_types -min_period -max_count 1 -verbose -digits 0
puts "u/CLK"
report_edges -from u/CLK -to u/CLK -digits 0
puts "peer/CLK"
report_edges -from peer/CLK -to peer/CLK -digits 0
