# Explicit named header ports are known by the port name, not the signal name.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog verilog_port_bundle_bus.v
link_design top
report_object_names [get_ports *]
foreach port [get_ports {o p}] {
  puts "[get_full_name $port] [get_property $port direction]"
}
report_net {q[1]}
