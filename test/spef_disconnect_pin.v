module top (in, out2, out3);
  input in;
  output out2, out3;
  wire n1;

  BUF_X1 u1 (.A(in), .Z(n1));
  BUF_X1 u2 (.A(n1), .Z(out2));
  BUF_X1 u3 (.A(n1), .Z(out3));
endmodule // top
