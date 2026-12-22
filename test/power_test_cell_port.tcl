# report_power with a cell whose test_cell does not have one of its output pins.
read_liberty power_test_cell_port.lib
read_verilog power_test_cell_port.v
link_design power_test_cell_port
create_clock -name clk -period 10
set_power_activity -input_ports a -activity 0.1 -duty 0.5
report_power
