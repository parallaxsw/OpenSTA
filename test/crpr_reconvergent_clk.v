module top (clk, d, q, q5);
  input clk, d;
  output q, q5;
  wire x1, x2, x3, y1, y2, y3, gclk, q1, div, q4;
  BUFx2_ASAP7_75t_R bx1 (.A(clk), .Y(x1));
  BUFx2_ASAP7_75t_R bx2 (.A(x1), .Y(x2));
  BUFx2_ASAP7_75t_R bx3 (.A(x2), .Y(x3));
  BUFx2_ASAP7_75t_R by1 (.A(clk), .Y(y1));
  BUFx2_ASAP7_75t_R by2 (.A(y1), .Y(y2));
  BUFx2_ASAP7_75t_R by3 (.A(y2), .Y(y3));
  AND2x2_ASAP7_75t_R g1 (.A(x3), .B(y3), .Y(gclk));
  DFFHQx4_ASAP7_75t_R r1 (.CLK(x3), .D(d), .Q(q1));
  DFFHQx4_ASAP7_75t_R r2 (.CLK(gclk), .D(q1), .Q(q));
  DFFHQx4_ASAP7_75t_R r3 (.CLK(gclk), .D(q5), .Q(div));
  DFFHQx4_ASAP7_75t_R r4 (.CLK(div), .D(q1), .Q(q4));
  DFFHQx4_ASAP7_75t_R r5 (.CLK(x3), .D(q4), .Q(q5));
endmodule
