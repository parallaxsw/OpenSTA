# Preserve distinct conditional widths and keep one WIDTH for duplicate keys.
source helpers.tcl
read_liberty sdf_width_modes.lib
read_verilog sdf_width_modes.v
link_design top

set out [make_result_file "write_sdf_width.sdf"]
write_sdf -no_timestamp -no_version -include_typ -digits 0 $out
report_file $out
