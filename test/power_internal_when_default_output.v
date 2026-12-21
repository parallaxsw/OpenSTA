module top (clk, a, b, en);
  input clk, a, b, en;
  wire z1, z2, q;
  AND_WHEN_DEFAULT u_and (.A1(a), .A2(b), .Z(z1));
  XOR_WHEN_DEFAULT u_xor (.A(a), .B(b), .Z(z2));
  DFF_WHEN_DEFAULT u_dff (.D(a), .EN(en), .CK(clk), .Q(q));
endmodule
