# Filter hierarchical instances by liberty_cell.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog get_cells_filter_liberty_cell.v
link_design top
report_object_full_names [get_cells -hierarchical * -filter liberty_cell==BUF_X1]
