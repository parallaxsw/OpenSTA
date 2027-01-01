module sub (a, z);
  input a;
  output z;

  BUF_X1 u (.A(a), .Z(z));
endmodule // sub

module top (in, out2, out3, out5, out6);
  input in;
  output out2, out3, out5, out6;
  wire n1, n4, n5;

  BUF_X1 u1 (.A(in), .Z(n1));
  sub s2 (.a(n1), .z(out2));
  sub s3 (.a(n1), .z(out3));
  sub s4 (.a(in), .z(n4));
  BUF_X1 u5 (.A(n4), .Z(out5));
  BUF_X1 u6 (.A(n5), .Z(out6));
endmodule // top
