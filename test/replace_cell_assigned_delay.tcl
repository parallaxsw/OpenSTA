# replace_cell keeps set_assigned_delay/check values.
read_liberty ../examples/nangate45_slow.lib.gz
read_verilog ../examples/example1.v
link_design top
create_clock -name clk -period 10 {clk1 clk2 clk3}
set_assigned_delay -cell -from u1/A -to u1/Z 0.5
set_assigned_check -setup -from r3/CK -to r3/D 0.3
report_edges -from u1/A -to u1/Z
report_edges -from r3/CK -to r3/D

replace_cell u1 NangateOpenCellLibrary_slow/BUF_X4
replace_cell r3 NangateOpenCellLibrary_slow/DFF_X2
report_edges -from u1/A -to u1/Z
report_edges -from r3/CK -to r3/D

unset_assigned_delay -cell -from u1/A -to u1/Z
unset_assigned_check -setup -from r3/CK -to r3/D
report_edges -from u1/A -to u1/Z
report_edges -from r3/CK -to r3/D
