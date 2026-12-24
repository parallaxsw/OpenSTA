module top (clk, d0, d1, .q({q1, q0}));
  input clk, d0, d1;
  output q1, q0;
  DFF_X1 r0 (.D(d0), .CK(clk), .Q(q0));
  DFF_X1 r1 (.D(d1), .CK(clk), .Q(q1));
endmodule

module parent (clk, a, b, x1, x0);
  input clk, a, b;
  output x1, x0;
  top_model u (.clk(clk), .d0(a), .d1(b), .q({x1, x0}));
endmodule
