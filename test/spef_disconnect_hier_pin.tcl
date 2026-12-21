# disconnect_pin on a load inside a hierarchical instance after read_spef
# deletes the reduced parasitics of the driver on the highest net.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog spef_disconnect_hier_pin.v
link_design top
read_spef spef_disconnect_hier_pin.spef
report_buffer_pi_model u1
disconnect_pin s2/a s2/u/A
report_buffer_pi_model u1
# Moving a hierarchical pin to another net moves its driver onto that
# net's parasitic network.
report_buffer_pi_model s4/u
disconnect_pin n4 s4/z
connect_pin n5 s4/z
report_buffer_pi_model s4/u
