# delete_instance removes the deleted pins from the parasitics read with read_spef.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog spef_delete_instance.v
link_design top
read_spef spef_delete_instance.spef
report_net n1
delete_instance u2
report_net n1
disconnect_pin n1 u3/A
report_net n1
