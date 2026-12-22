# Noise delays follow the command arguments and replace earlier annotations.
suppress_msg 1212 1645
read_liberty asap7_simple.lib.gz
read_verilog ../examples/noise_delay1.v
link_design top
read_spef -keep_capacitive_coupling ../examples/noise_delay1.spef
sta::set_delay_calculator prima
source ../examples/noise_delay1.sdc

report_noise_delays -max -digits 1
report_noise_delays -min -digits 1
report_noise_delays -min_coupling_sum_ratio 100 -digits 1

annotate_noise_delays
report_checks -from in1 -unconstrained \
  -fields {input_pin noise_delay} -digits 1
annotate_noise_delays
report_checks -from in1 -unconstrained \
  -fields {input_pin noise_delay} -digits 1
