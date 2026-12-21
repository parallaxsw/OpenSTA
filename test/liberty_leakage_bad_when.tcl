# A leakage_power group whose when names an unknown port is ignored when
# a group without a when covers the cell. P(A) = 0.5, so u1 leakage is
# 8.0nW * 0.5 + 5.0nW * 0.5.
# Without such a group the bad groups are kept without a when, so u2
# leakage is the last one, 7.0nW.
read_liberty liberty_leakage_bad_when.lib
read_verilog liberty_leakage_bad_when.v
link_design top
report_power -instances {u1 u2}
