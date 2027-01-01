# delay of the edge that closes a loop
set sta_dynamic_loop_breaking 1
read_liberty asap7_small.lib.gz
read_verilog levelize_loop_cut_move.v
link_design top
set_input_delay 0 [get_ports {in0 in1}]
set_output_delay 0 [get_pins g2/Y]
report_checks -unconstrained -from in0 -to g2/Y
