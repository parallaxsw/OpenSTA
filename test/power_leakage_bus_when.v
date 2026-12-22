module top (a, en, z);
  input [1:0] a;
  input en;
  output [1:0] z;
  BUF2 u1 (.A(a), .EN(en), .Z(z));
endmodule
