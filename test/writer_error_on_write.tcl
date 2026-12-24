source writer_error_helpers.tcl

# Report the write error even when close succeeds.
run_writer_error_test writer_error_on_write {
  -e inject=write:error=ENOSPC:when=1
}
