# get_fanout -from empty list
read_liberty nangate45_small.lib.gz
read_verilog ../examples/example1.v
link_design top
puts "[llength [get_fanout -from {}]] pins"
