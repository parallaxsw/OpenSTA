# write_verilog net with the same name as a port it is not connected to.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog verilog_port_bundle_write3.v
link_design top
catch { write_verilog [make_result_file "verilog_port_bundle_write3.v"] } error
puts $error
