# find_pin on an explicit named module header port.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog verilog_port_bundle_find_pin.v
link_design top
puts [get_full_name [[get_cells u] find_pin px]]
