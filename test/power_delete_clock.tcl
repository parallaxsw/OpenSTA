# report_power after delete_clock.
read_liberty asap7_small.lib.gz
read_verilog clock_delete_inst.v
link_design top
set_power_activity -input -density 0.01 -duty 0.5
create_clock -name clk -period 500 {clk1 clk2}
report_power > /dev/null
delete_clock clk
report_power
