module top (in, out);
  input in;
  output out;
  wire n1;
  BUF_X16 u1 (.A(in), .Z(n1));
  BUF_X1 u2 (.A(n1), .Z(out));
endmodule
