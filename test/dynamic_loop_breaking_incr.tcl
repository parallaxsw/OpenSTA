# incremental arrivals through loops with sta_dynamic_loop_breaking
read_liberty asap7_small.lib.gz
read_verilog dynamic_loop_breaking_incr.v
link_design top
set sta_dynamic_loop_breaking 1
create_clock -name clk -period 500
set_input_delay 0 -clock clk [all_inputs]
set_output_delay 0 -clock clk [all_outputs]
report_checks -to out1 -format end
report_checks -to out2 -format end

puts "slower u1"
set_assigned_delay -cell -from u1/A -to u1/Y 100
report_checks -to out1 -format end
puts "faster u1"
set_assigned_delay -cell -from u1/A -to u1/Y 30
report_checks -to out1 -format end

# Loop exceptions do not break all of the paths around these loops.
puts "slower g4"
set_assigned_delay -cell -from g4/A -to g4/Y 100
report_checks -to out2 -format end
puts "faster g4"
set_assigned_delay -cell -from g4/A -to g4/Y 30
report_checks -to out2 -format end
