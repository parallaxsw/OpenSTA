module top (clk, d, q);
  input clk, d;
  output q;
  wire x1, x2, x3, y1, z1, yz, gclk, q1;
  BUFx2_ASAP7_75t_R bx1 (.A(clk), .Y(x1));
  BUFx2_ASAP7_75t_R bx2 (.A(x1), .Y(x2));
  BUFx2_ASAP7_75t_R bx3 (.A(x2), .Y(x3));
  BUFx2_ASAP7_75t_R by1 (.A(clk), .Y(y1));
  BUFx2_ASAP7_75t_R bz1 (.A(clk), .Y(z1));
  AND2x2_ASAP7_75t_R g1 (.A(y1), .B(z1), .Y(yz));
  AND2x2_ASAP7_75t_R g2 (.A(x3), .B(yz), .Y(gclk));
  DFFHQx4_ASAP7_75t_R r1 (.CLK(x3), .D(d), .Q(q1));
  DFFHQx4_ASAP7_75t_R r2 (.CLK(gclk), .D(q1), .Q(q));
endmodule
