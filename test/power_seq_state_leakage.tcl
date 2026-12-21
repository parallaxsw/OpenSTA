# Leakage when conditions on the state of a register whose Q or QN pin
# has annotated activity. P(D) = 0.5, so without annotation P(IQ) = 0.5.
read_liberty power_seq_state_leakage.lib
read_verilog power_seq_state_leakage.v
link_design top
create_clock -name clk -period 10 [get_ports clk]
set_power_activity -input_ports d -activity 0.1 -duty 0.5
# r1/Q has duty 0.9: leakage 10nW * 0.9 + 2nW * 0.1.
set_power_activity -pins r1/Q -activity 0.2 -duty 0.9
# r2/QN (IQN) has duty 0.9: leakage 10nW * 0.1 + 2nW * 0.9.
set_power_activity -pins r2/QN -activity 0.2 -duty 0.9
# r4/QN (!IQ) has duty 0.9: leakage 10nW * 0.1 + 2nW * 0.9.
set_power_activity -pins r4/QN -activity 0.2 -duty 0.9
# r5/Q and r5/QN disagree; IQ and IQN both follow Q:
# leakage 10nW * 0.9 + 2nW * 0.1.
set_power_activity -pins r5/Q -activity 0.2 -duty 0.9
set_power_activity -pins r5/QN -activity 0.2 -duty 0.6
report_power -instances {r1 r2 r3 r4 r5}
# r1/QN follows the annotated state.
puts "r1/QN [get_property [get_pins r1/QN] activity]"
