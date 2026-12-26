# Bus subscript that is not an integer.
read_liberty nangate45_small.lib.gz
read_verilog reg1_nangate45.v
link_design top
get_ports {in1[foo]}
