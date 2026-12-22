# Clock to output internal_power groups with and without when.
read_liberty power_internal_when_flop.lib
read_verilog power_internal_when_flop.v
link_design top
create_clock -name clk -period 10 clk
set_power_activity -pins {u1/Q u2/Q} -activity 0.25 -duty 0.5
report_power -instances {u1 u2}
