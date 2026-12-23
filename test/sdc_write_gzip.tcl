# Check the decompressed output of write_sdc -gzip.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog ../examples/example1.v
link_design top
create_clock -name clk -period 10 [get_ports clk1]

set output [make_result_file sdc_write_gzip.sdc.gz]
write_sdc -no_timestamp -gzip $output
report_file $output
