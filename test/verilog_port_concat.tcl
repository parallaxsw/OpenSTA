# Concatenation port expression in the module header.
read_liberty nangate45_small.lib.gz
read_verilog verilog_port_concat.v
link_design top
