module top (clk, d, en, q1, q2);
  input clk, d, en;
  output q1, q2;
  DFF_EN_COVERED r1 (.D(d), .EN(en), .CK(clk), .Q(q1));
  DFF_EN_PARTIAL r2 (.D(d), .EN(en), .CK(clk), .Q(q2));
endmodule
