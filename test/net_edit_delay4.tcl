# Multi-driver net delay after replacing a load cell.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog net_edit_delay2.v
link_design top
create_clock -name clk -period 10
set_input_delay 0 -clock clk [all_inputs]
set_output_delay 0 -clock clk [all_outputs]
report_checks -to out1 > /dev/null
replace_cell u3 BUF_X1
report_checks -to out1
