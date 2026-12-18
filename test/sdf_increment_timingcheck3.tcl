# An incremental-only read adds the buffer delays and skips the SETUP.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog write_timing_model7.v
link_design top
read_sdf sdf_increment_timingcheck1.sdf
read_sdf sdf_increment_timingcheck2.sdf
read_sdf -incremental_only sdf_increment_timingcheck3.sdf
report_edges -from u1/A -to u1/Z -digits 3
report_edges -from r1/CK -to r1/D -digits 3
