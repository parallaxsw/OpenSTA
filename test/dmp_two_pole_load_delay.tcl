# dmp_ceff_two_pole load delay and slew with a driver slew longer than the wire delay
read_liberty nangate45_small.lib.gz
read_verilog dmp_two_pole_load_delay.v
link_design top
set_input_transition 0.2 in
read_spef dmp_two_pole_load_delay.spef
set_delay_calculator dmp_ceff_two_pole
report_slews -digits 5 u1/Z
report_edges -digits 5 -from u1/Z -to u2/A
report_slews -digits 5 u2/A
