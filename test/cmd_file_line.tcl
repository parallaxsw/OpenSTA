# Warning line numbers in a command file on the command line.
source helpers.tcl
set cmd_file [make_result_file cmd_file_line_warn.tcl]
set stream [open $cmd_file w]
puts $stream {
sta::sta_warn 1 "warning on line 2"
if { 1 } {
  sta::sta_warn 1 "command starts on line 3"
}}
close $stream
puts [exec [info nameofexecutable] -no_init -no_splash -exit $cmd_file]
