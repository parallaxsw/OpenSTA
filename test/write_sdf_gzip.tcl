# Check the decompressed output of write_sdf -gzip.
source helpers.tcl
read_liberty write_sdf_width.lib
read_verilog sdf_width_modes.v
link_design top

set output [make_result_file write_sdf_gzip.sdf.gz]
write_sdf -no_timestamp -no_version -include_typ -digits 0 -gzip $output
report_file $output
