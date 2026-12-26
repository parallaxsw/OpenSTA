# Filter hierarchical instances by liberty_cell.
read_liberty asap7_small.lib.gz
read_verilog port_delay_hier_pin.v
link_design top
report_object_full_names [get_cells -hierarchical * -filter liberty_cell==BUFx2_ASAP7_75t_R]
