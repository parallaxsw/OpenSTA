# Write the default pulse width before conditional widths on the same edge.
source helpers.tcl
read_liberty write_sdf_width.lib
read_verilog sdf_width_modes.v
link_design top

set out [make_result_file "write_sdf_width.sdf"]
write_sdf -no_timestamp -no_version -include_typ -digits 0 $out
report_file $out
