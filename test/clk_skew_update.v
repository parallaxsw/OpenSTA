module top (clk, d, q);
  input clk, d;
  output q;
  wire c1, c2, n;
  BUF_X1 b1 (.A(clk), .Z(c1));
  BUF_X1 b2 (.A(c1), .Z(c2));
  DFF_X1 r1 (.CK(c1), .D(d), .Q(n));
  DFF_X1 r2 (.CK(c2), .D(n), .Q(q));
endmodule
