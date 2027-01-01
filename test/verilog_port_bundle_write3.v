module top (.a(b), .b(a));
  input b;
  output a;
  INV_X1 g (.A(b), .ZN(a));
endmodule
