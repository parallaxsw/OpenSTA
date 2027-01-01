module top (.p({a, y}));
  input a;
  output y;
  INV_X1 g (.A(a), .ZN(y));
endmodule
