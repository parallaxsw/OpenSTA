module top (clk, in, .o(out), .p({q[1], y}));
  input clk;
  input [3:0] in;
  output [1:0] out;
  output [1:1] q;
  output y;
  DFF_X1 r0 (.D(in[0]), .CK(clk), .Q(out[0]));
  DFF_X1 r1 (.D(in[1]), .CK(clk), .Q(out[1]));
  DFF_X1 r2 (.D(in[2]), .CK(clk), .Q(q[1]));
  DFF_X1 r3 (.D(in[3]), .CK(clk), .Q(y));
endmodule
