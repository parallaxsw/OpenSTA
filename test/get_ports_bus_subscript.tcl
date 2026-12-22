# Bus subscript that is not an integer.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog ../examples/example1.v
link_design top
get_ports {in1[foo]}
