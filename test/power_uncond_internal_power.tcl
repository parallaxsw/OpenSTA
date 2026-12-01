# Do not double-count unconditional internal_power groups when conditional
# (when) groups cover the same (related_pin, related_pg_pin, rise/fall).
read_liberty power_uncond_internal_power.lib
read_verilog power_uncond_internal_power.v
link_design top
create_clock -name clk -period 10 [get_ports clk]
set_input_transition 0.1 [all_inputs]
set_load 0.0 [all_outputs]
set_power_activity -input_ports [get_ports d] -activity 0.0 -duty 0.0
set_power_activity -input_ports [get_ports a1] -activity 0.0 -duty 0.5
set_power_activity -input_ports [get_ports a2] -activity 0.0 -duty 0.5
set_power_activity -input_ports [get_ports b1] -activity 1.0 -duty 0.5
set_power_activity -input_ports [get_ports en] -activity 0.0 -duty 0.5
report_power -instances {u_dff u_a21o u_buf} -digits 4
