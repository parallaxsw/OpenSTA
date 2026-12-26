# write_timing_model with a bundle port from a named port in the module header
source "helpers.tcl"
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog write_timing_model_port_bundle.v
link_design top
create_clock -name clk -period 10 [get_ports clk]
set model [make_result_file write_timing_model_port_bundle.lib]
write_timing_model -cell_name top_model $model
report_file $model

read_verilog write_timing_model_port_bundle.v
link_design parent
foreach net {x1 x0} {
  foreach pin [get_pins -of_objects [get_nets $net]] {
    puts "$net [get_full_name $pin]"
  }
}
