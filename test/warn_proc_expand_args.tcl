# Warning from a command in a proc that expands its args.
read_liberty nangate45_small.lib.gz
read_verilog reg1_nangate45.v
link_design top
proc false_path { args } {
  set_false_path {*}$args
}
false_path -from nosuch
