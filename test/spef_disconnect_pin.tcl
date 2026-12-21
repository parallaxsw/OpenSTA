# disconnect_pin after read_spef keeps the grounded cap of the pin's parasitic node.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog spef_disconnect_pin.v
link_design top
set_delay_calculator prima
read_spef spef_disconnect_pin.spef
report_net n1
disconnect_pin n1 u2/A
report_net n1
