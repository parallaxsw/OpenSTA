# report_checks -format json -fields wire
read_liberty asap7_small.lib.gz
read_verilog reg1_asap7.v
link_design top
create_clock -name clk -period 500 {clk1 clk2 clk3}
report_checks -from r1 -format json -fields wire
report_checks -from r1 -fields wire
