# Changing an input delay on a hierarchical pin after timing is found
# updates the arrivals of its leaf loads.
read_liberty asap7_small.lib.gz
read_verilog port_delay_hier_pin.v
link_design top
create_clock -name clk -period 1000
set_input_delay -clock clk 100 [get_ports a]
set_output_delay -clock clk 200 [get_ports z1]
report_checks -to z1 -format slack_only
# Leaf pins sub1/u1/A, sub1/u2/A.
set_input_delay -clock clk 300 [get_pins sub1/in]
report_checks -to z1 -format slack_only
set_input_delay -clock clk 400 [get_pins sub1/in]
report_checks -to z1 -format slack_only
unset_input_delay -clock clk [get_pins sub1/in]
report_checks -to z1 -format slack_only
