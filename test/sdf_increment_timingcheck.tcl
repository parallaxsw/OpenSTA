# INCREMENT affects the delay block. The following SETUP is a replacement.
source helpers.tcl
read_liberty ../examples/nangate45_typ.lib.gz
read_verilog write_timing_model7.v
link_design top
create_clock -name clk -period 10 [get_ports clk]
set_cmd_units -time ps

proc annotate {type rise fall setup args} {
  set path [make_result_file sdf_increment_timingcheck.sdf]
  set f [open $path w]
  puts $f [format {(DELAYFILE (SDFVERSION "3.0") (TIMESCALE 1ps)
    (CELL (CELLTYPE "BUF_X1") (INSTANCE u1)
      (DELAY (%s (IOPATH A Z (%s) (%s)))))
    (CELL (CELLTYPE "DFF_X1") (INSTANCE r1)
      (TIMINGCHECK (SETUP (posedge D) (posedge CK) (%s)))))} $type $rise $fall $setup]
  close $f
  read_sdf {*}$args $path
}

proc show_delays {} {
  foreach edge [get_timing_edges -from u1/A -to u1/Z] {
    foreach arc [$edge timing_arcs] {
      puts "buffer [$arc to_edge_name] [$edge arc_delay_strings $arc 0 0]"
    }
  }
  foreach edge [get_timing_edges -from r1/CK -to r1/D] {
    if {[$edge role] eq "setup"} {
      foreach arc [$edge timing_arcs] {
        if {[$arc to_edge_name] eq "rise"} {
          puts "setup [$edge arc_delay_strings $arc 0 0]"
        }
      }
    }
  }
}

annotate ABSOLUTE 40 50 25
annotate INCREMENT 5 7 60
show_delays
annotate INCREMENT 5 7 90 -incremental_only
show_delays
