# Explicit named header ports with bus signals use the bus declarations.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog verilog_port_bundle_bus.v
link_design top
foreach port [get_ports {out* q* y}] {
  puts "[get_full_name $port] [get_property $port direction]"
}
