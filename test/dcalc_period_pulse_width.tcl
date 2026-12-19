# Check period and low pulse width on one pin before and after slew changes.
read_liberty dcalc_period_pulse_width.lib
read_verilog dcalc_period_pulse_width.v
link_design top
create_clock -name clk -period 80 -waveform {0 60} [get_ports clk]
set_propagated_clock [get_clocks clk]
set_input_transition 10 [get_ports clk]
report_check_types -min_pulse_width -min_period -max_count 2

set_assigned_transition -rise 20 [get_pins u/CLK]
report_check_types -min_pulse_width -min_period -max_count 2

set_assigned_transition -fall 30 [get_pins u/CLK]
report_check_types -min_pulse_width -min_period -max_count 2
