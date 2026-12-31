# Clock pins with activity measured by a SAIF file. clk_a, clk_b and clk_c
# are declared with a 10ns period (2e8 transitions/s). clk_a runs throughout,
# clk_b stops after half of the window and clk_c never runs. clk_d (5ns) is
# not in the file, so it keeps its declared activity.
read_liberty power_annotated_clock.lib
read_verilog power_annotated_clock.v
link_design top
create_clock -name clk_a -period 10 [get_ports clk_a]
create_clock -name clk_b -period 10 [get_ports clk_b]
create_clock -name clk_c -period 10 [get_ports clk_c]
create_clock -name clk_d -period 5 [get_ports clk_d]
read_saif -scope top power_measured_clock.saif
foreach pin {ra/CK rb/CK rc/CK rd/CK} {
  puts "$pin [get_property [get_pins $pin] activity]"
}
report_power -instances {ra rb rc rd}
