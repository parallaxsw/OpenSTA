# disconnect_pin after read_spef keeps the grounded cap of the pin's parasitic node.
read_liberty asap7_small.lib.gz
read_verilog reg1_asap7.v
link_design top
set_delay_calculator prima
read_spef reg1_asap7.spef
report_net r1q
disconnect_pin r1q u2/A
report_net r1q
