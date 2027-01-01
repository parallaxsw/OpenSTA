module top (clk, d, q);
  input clk, d;
  output q;
  wire x1, y1, gclk, q1;
  BUFx2_ASAP7_75t_R bx1 (.A(clk), .Y(x1));
  BUFx2_ASAP7_75t_R by1 (.A(clk), .Y(y1));
  AND2x2_ASAP7_75t_R g1 (.A(x1), .B(y1), .Y(gclk));
  DFFHQx4_ASAP7_75t_R r1 (.CLK(x1), .D(d), .Q(q1));
  DFFHQx4_ASAP7_75t_R r2 (.CLK(gclk), .D(q1), .Q(q));
  DHLx1_ASAP7_75t_R l1 (.CLK(gclk), .D(q1), .Q());
  DHLx1_ASAP7_75t_R l2 (.CLK(gclk), .D(q1), .Q());
endmodule
