module top (clk, d0, .o(q0));
  input clk, d0;
  output q0;
  DFF_X1 r0 (.D(d0), .CK(clk), .Q(q0));
endmodule

module parent (clk, a, x);
  input clk, a;
  output x;
  top_model u (.clk(clk), .d0(a), .o(x));
endmodule
