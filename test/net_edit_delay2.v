module top (in1, in2, en1, en2, out1, out2);
  input in1, in2, en1, en2;
  output out1, out2;
  wire n1, n2;
  BUF_X1 u1 (.A(in1), .Z(n2));
  TBUF_X1 t1 (.A(n2), .EN(en1), .Z(n1));
  TBUF_X2 t2 (.A(in2), .EN(en2), .Z(n1));
  BUF_X1 u2 (.A(n1), .Z(out1));
  BUF_X16 u3 (.A(n1), .Z(out2));
endmodule
