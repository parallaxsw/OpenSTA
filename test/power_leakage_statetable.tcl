# leakage_power when conditions that reference a statetable internal port.
read_liberty power_leakage_statetable.lib
read_verilog power_leakage_statetable.v
link_design top
create_clock -name clk -period 10 [get_ports clk]
report_power -instances u1
