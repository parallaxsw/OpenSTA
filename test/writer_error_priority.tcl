source writer_error_helpers.tcl

# Report the first write error even when close also fails.
run_writer_error_test writer_error_priority {
  -e inject=write:error=ENOSPC:when=1
  -e inject=close:error=EIO:when=1
}
