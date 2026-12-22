module top (clk, d, en);
  input clk, d, en;
  wire q1, q2;
  DFF u1 (.D(d), .EN(en), .CK(clk), .Q(q1));
  DFF_WHEN u2 (.D(d), .EN(en), .CK(clk), .Q(q2));
endmodule
