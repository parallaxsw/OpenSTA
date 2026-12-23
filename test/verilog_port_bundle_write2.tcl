# write_verilog named port with input and output signals.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog verilog_port_bundle_write2.v
link_design top
set verilog_file [make_result_file "verilog_port_bundle_write2.v"]
write_verilog $verilog_file
report_file $verilog_file
