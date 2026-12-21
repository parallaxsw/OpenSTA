# Test average activity reporting through report_activity_annotation.
read_liberty power_net_activity.lib
read_verilog power_net_activity.v
link_design top
create_clock -name clk -period 10 [get_ports clk]

report_activity_annotation

# Vectorless activity mode (no simulation duration).
set_power_activity -input -activity 0.2 -duty 0.5
report_activity_annotation -average_activity

# The unannotated input keeps its propagated rate times the short VCD duration.
read_vcd -scope top power_net_activity_short.vcd
report_activity_annotation -average_activity -group primary_input

# Read VCD (100ns = 10 clock periods).
read_vcd -scope top power_net_activity.vcd
report_activity_annotation -average_activity
report_activity_annotation -average_activity -group sequential
report_activity_annotation -average_activity -group combinational
report_activity_annotation -average_activity -group clock
report_activity_annotation -average_activity -group macro
report_activity_annotation -average_activity -group pad
report_activity_annotation -average_activity -group primary_input

# A later short VCD only annotates in_a; the earlier seq_out count stays exact.
read_vcd -scope top power_net_activity_short.vcd
report_activity_annotation -average_activity -group sequential

# A group cannot be selected without average activity.
if { [catch {report_activity_annotation -group sequential} msg] } {
  puts $msg
}

# Invalid group error check.
if { [catch {report_activity_annotation -average_activity -group bogus} msg] } {
  puts $msg
}
