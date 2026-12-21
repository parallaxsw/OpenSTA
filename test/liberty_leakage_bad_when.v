module top (a, z1, z2);
  input a;
  output z1, z2;
  BUF_BAD_WHEN u1 (.A(a), .Z(z1));
  BUF_ALL_BAD_WHEN u2 (.A(a), .Z(z2));
endmodule
