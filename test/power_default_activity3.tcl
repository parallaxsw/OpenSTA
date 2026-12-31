# Default input activity with different clocks in each mode.
read_liberty ../examples/asap7_small_ff.lib.gz
read_verilog reg1_asap7.v
link_design top
read_sdc -mode mode1 ../examples/mcmm2_mode1.sdc
read_sdc -mode mode2 ../examples/mcmm2_mode2.sdc
define_scene scene1 -mode mode1 -liberty asap7_small_ff
define_scene scene2 -mode mode2 -liberty asap7_small_ff
report_power -scene scene1
report_power -scene scene2
