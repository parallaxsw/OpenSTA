module top (clk, d0, d1, .q({q1, q0}));
  input clk, d0, d1;
  output q1, q0;
  DFF_X1 r0 (.D(d0), .CK(clk), .Q(q0));
  DFF_X1 r1 (.D(d1), .CK(clk), .Q(q1));
endmodule
