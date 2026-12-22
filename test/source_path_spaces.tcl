# Command file with spaces and tcl syntax in its path.
source helpers.tcl
set dir [make_result_file {source_path_spaces {dir} [dir] $dir}]
file mkdir $dir
set cmd_file [file join $dir "cmd file.tcl"]
set stream [open $cmd_file w]
puts $stream {puts "sourced [file tail [info script]]"}
close $stream
puts [exec [info nameofexecutable] -no_init -no_splash -exit $cmd_file]
