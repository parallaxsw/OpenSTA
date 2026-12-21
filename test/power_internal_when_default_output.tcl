# Output internal_power groups without when cover only the states the when
# groups of the same related pin do not.
read_liberty power_internal_when_default_output.lib
read_verilog power_internal_when_default_output.v
link_design top
create_clock -name clk -period 10 clk
set_power_activity -input_ports {a b} -activity 0.5 -duty 0.5
set_power_activity -input_ports en -activity 0.1 -duty 0.25
set_power_activity -pins u_and/Z -activity 0.25 -duty 0.25
set_power_activity -pins u_xor/Z -activity 0.5 -duty 0.5
set_power_activity -pins u_dff/Q -activity 0.25 -duty 0.5
report_power -instances {u_and u_xor u_dff} -digits 4
