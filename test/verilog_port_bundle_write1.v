module top (a, b, y);
  input a, b;
  output y;
  sub u1 (.i(a));
  sub u2 (.i(b), .o(y));
endmodule

module sub (.i(x), .o(z));
  input x;
  output z;
  INV_X1 g (.A(x), .ZN(z));
endmodule
