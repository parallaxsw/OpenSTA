# write_liberty recovery and removal checks
source helpers.tcl
read_liberty liberty_write_recovery_removal.lib
set lib_file [make_result_file "liberty_write_recovery_removal.lib"]
sta::write_liberty [get_libs liberty_write_recovery_removal] $lib_file
report_file $lib_file
