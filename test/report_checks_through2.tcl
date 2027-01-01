# Keep all three paths when exception states merge at l1/Y with CRPR enabled.
suppress_msg 1212
read_liberty asap7_simple.lib.gz
read_verilog ../examples/noise_delay1.v
link_design top

set sta_crpr_enabled 1
create_clock -name clk -period 500
set_input_delay -clock clk 0 {in1 in2 in3}
set_output_delay -clock clk 0 out1

# Before l1/Y, in1 and in2 match different -through lists and in3 matches neither.
set_false_path -setup -through [get_pins {u1/A l1/Y}] -rise_to out1
set_multicycle_path 2 -setup -through [get_pins {u1/B l1/Y}] -rise_to out1

report_checks -fall_to out1 -endpoint_path_count 4 -format summary
report_checks -fall_to out1 -endpoint_path_count 4 -format summary \
  -unique_edges_to_endpoint
report_checks -rise_to out1
