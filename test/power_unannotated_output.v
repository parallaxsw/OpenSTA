module top (clk, d, a, si, se, q1, qm1, y1, q2, q3, so3);
  input clk, d, a, si, se;
  output q1, qm1, y1, q2, q3, so3;
  wire z1;
  DFF_FUNCLESS r1 (.D(d), .A(a), .CK(clk), .Q(q1), .QM(qm1), .Z(z1));
  INV u1 (.A(z1), .Y(y1));
  SDFF_TEST_CELL r2 (.D(d), .SI(si), .SE(se), .CK(clk), .Q(q2));
  SDFF_OWN_FF r3 (.D(d), .SI(si), .SE(se), .CK(clk), .Q(q3), .SO(so3));
endmodule
