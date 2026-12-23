# leakage_power when conditions that reference a bus port.
read_liberty power_leakage_bus_when.lib
read_verilog power_leakage_bus_when.v
link_design top
report_power -instances u1
