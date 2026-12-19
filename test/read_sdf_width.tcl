# Apply a bare WIDTH to both CLK modes and match conditional widths on SETN.
read_liberty sdf_width_modes.lib
read_verilog sdf_width_modes.v
link_design top
read_sdf read_sdf_width.sdf

puts "u/CLK"
report_edges -from u/CLK -to u/CLK -digits 0
puts "u/SETN"
report_edges -from u/SETN -to u/SETN -digits 0
puts "peer/SETN"
report_edges -from peer/SETN -to peer/SETN -digits 0
