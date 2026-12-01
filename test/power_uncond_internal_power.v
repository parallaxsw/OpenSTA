module top (input clk, input d, input a1, input a2, input b1, input en,
            output q, output x, output y);
  TEST_DFF u_dff (.CLK(clk), .D(d), .Q(q));
  TEST_A21O u_a21o (.A1(a1), .A2(a2), .B1(b1), .X(x));
  SPLIT_RF_BUF u_buf (.A(b1), .EN(en), .Y(y));
endmodule
