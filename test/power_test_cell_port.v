module power_test_cell_port (a, z);
  input a;
  output z;
  SCAN_BUF u1 (.A(a), .Z(z));
endmodule
