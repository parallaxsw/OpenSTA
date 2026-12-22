module buf2 (in, out);
  input in;
  output out;
  wire n1;
  BUF_X1 b1 (.A(in), .Z(n1));
  BUF_X2 b2 (.A(n1), .Z(out));
endmodule

module top (in, out);
  input in;
  output out;
  buf2 h1 (.in(in), .out(out));
endmodule
