# Instance of a timing model with a one-member bundle port from a named
# scalar port in the module header
source "helpers.tcl"
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog write_timing_model_port_bundle_scalar.v
link_design top
create_clock -name clk -period 10 [get_ports clk]
set model [make_result_file write_timing_model_port_bundle_scalar.lib]
write_timing_model -cell_name top_model $model

read_verilog write_timing_model_port_bundle_scalar.v
link_design parent
foreach pin [get_pins -of_objects [get_nets x]] {
  puts "x [get_full_name $pin]"
}
