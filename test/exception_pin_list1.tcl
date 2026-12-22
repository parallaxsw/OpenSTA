# Path exceptions -from/-to lists of pin and cell objects.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog ../examples/example1.v
link_design top
create_clock -name clk -period 10 {clk1 clk2 clk3}
set_false_path -from [all_registers -clock_pins] -to [all_registers -data_pins]
set_multicycle_path 2 -from [all_registers -cells]
set_max_delay 5 -from [list [get_ports in1] [get_pins r1/CK]] -to [get_clocks clk]
set sdc_file [make_result_file exception_pin_list1.sdc]
write_sdc -no_timestamp $sdc_file
report_file $sdc_file
