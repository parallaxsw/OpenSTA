module top(input clk, a, b, c, output q);
  wire ck1, ck2, q1, q2, q3, x, y;

  BUF_X1 c1 (.A(clk), .Z(ck1));
  BUF_X1 c2 (.A(clk), .Z(ck2));
  DFF_X1 r1 (.D(a), .CK(ck1), .Q(q1));
  DFF_X1 r2 (.D(b), .CK(ck2), .Q(q2));
  DFF_X1 r3 (.D(c), .CK(clk), .Q(q3));
  AND2_X1 g1 (.A1(q1), .A2(q2), .ZN(x));
  AND2_X1 g2 (.A1(x), .A2(q3), .ZN(y));
  DFF_X1 sink (.D(y), .CK(clk), .Q(q));
endmodule
