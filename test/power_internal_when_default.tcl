# An internal_power group without a when only covers the states that no
# when condition on the pin covers. The clock has 1e8 transitions/s.
read_liberty power_internal_when_default.lib
read_verilog power_internal_when_default.v
link_design top
create_clock -name clk -period 20 [get_ports clk]
foreach en_duty {1.0 0.25} {
  puts "P(EN) $en_duty"
  set_power_activity -input_ports en -activity 0.1 -duty $en_duty
  report_power -instances {r1 r2}
}
