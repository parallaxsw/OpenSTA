# report_activity_annotation unannotated count with annotated hierarchical pins
read_liberty asap7_small.lib.gz
read_verilog port_delay_hier_pin.v
link_design top
create_clock -name clk -period 1000
set_power_activity -pins [get_pins {sub1/* sub1/u1/* sub1/u2/*}] -activity 0.1
set_power_activity -input_ports a -activity 0.1
report_activity_annotation -report_unannotated -report_annotated
