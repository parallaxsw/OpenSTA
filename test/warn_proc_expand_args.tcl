# Warning from a command in a proc that expands its args.
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog ../examples/example1.v
link_design top
proc false_path { args } {
  set_false_path {*}$args
}
false_path -from nosuch
