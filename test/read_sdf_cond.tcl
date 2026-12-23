# Match IOPATH and SETUP when Liberty SDF conditions have trailing spaces.
read_liberty read_sdf_cond.lib
read_verilog read_sdf_cond.v
link_design top
read_sdf read_sdf_cond.sdf
report_edges -from u/CLK -to u/Q -digits 0
report_edges -from u/CLK -to u/D -digits 0
