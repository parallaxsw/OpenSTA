# Path exceptions -from/-to lists of pin and cell names.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog ../examples/example1.v
link_design top
create_clock -name clk -period 10 {clk1 clk2 clk3}
set_false_path -from {r1/CK r2/CK r3/CK} -to {r1/D r2/D r3/D}
set_multicycle_path 2 -from r*
set_max_delay 5 -from {in1 {r1/CK}} -to clk
set sdc_file [make_result_file exception_pin_list2.sdc]
write_sdc -no_timestamp $sdc_file
report_file $sdc_file
