module top (clk, d, q);
  input clk, d;
  output q;
  DFF u1 (.CK(clk), .D(d), .Q(q));
endmodule
