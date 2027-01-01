module sub (a, b);
  input a;
  output b;

  assign b = a;
  BUF_X1 u1 (.A(a));
  BUF_X1 u2 (.A(a));
endmodule // sub

module top (in);
  input in;
  wire n1, n2;

  BUF_X1 d1 (.A(in), .Z(n1));
  BUF_X16 d2 (.A(in));
  sub s (.a(n1), .b(n2));
  BUF_X1 u1 (.A(n1));
  BUF_X1 u2 (.A(n2));
  BUF_X1 u3 (.A(n2));
endmodule // top
