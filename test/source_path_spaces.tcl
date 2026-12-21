# Command file and ~/.sta init file with spaces or tcl syntax in their path.
source helpers.tcl

proc write_file { filename text } {
  set stream [open $filename w]
  puts $stream $text
  close $stream
}

proc run_sta { args } {
  set status [catch {exec [info nameofexecutable] -no_splash {*}$args 2>@1} output]
  puts "exit status $status"
  puts $output
}

set cmd_text {puts "sourced [file tail [file dirname [info script]]]/[file tail [info script]]"}
foreach dir_name {"source_path_spaces dir" "source_path_spaces {dir} [dir] $dir"} {
  set dir [make_result_file $dir_name]
  file mkdir $dir
  set cmd_file [file join $dir "cmd file.tcl"]
  write_file $cmd_file $cmd_text
  run_sta -no_init -exit $cmd_file
}

set home_dir [make_result_file "source_path_spaces home"]
file mkdir $home_dir
write_file [file join $home_dir ".sta"] {puts "init file sourced"}
set saved_home $env(HOME)
set env(HOME) $home_dir
run_sta -exit $cmd_file
set env(HOME) $saved_home
