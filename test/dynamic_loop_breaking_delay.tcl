# delay of the edge that closes a loop
set sta_dynamic_loop_breaking 1
read_liberty asap7_small.lib.gz
read_verilog levelize_loop_cut_move.v
link_design top
set_input_delay 0 [get_ports {in0 in1}]
set_output_delay 0 [get_pins g2/Y]
# before the slews after the loop edge are known
report_edges -from g2/B -to g2/Y
report_checks -unconstrained -from in0 -to g2/Y
# parallel driver
make_instance g3 asap7_small/AND2x2_ASAP7_75t_R
connect_pin in1 g3/A
connect_pin n6 g3/B
connect_pin n2 g3/Y
report_edges -from g2/B -to g2/Y
report_edges -from g3/B -to g3/Y
