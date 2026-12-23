# Multi-driver net delay after connecting a driver.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog net_edit_delay3.v
link_design top
create_clock -name clk -period 10
set_input_delay 0 -clock clk [all_inputs]
set_output_delay 0 -clock clk [all_outputs]
report_checks -to out1 > /dev/null
connect_pin n1 t2/Z
report_checks -to out1
