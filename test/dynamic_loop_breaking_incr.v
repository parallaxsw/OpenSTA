module top (in1, in2, in3, out1, out2);
  input in1, in2, in3;
  output out1, out2;
  wire n1, n2, n3, n4, n5, n6, n7, n8;
  AND2x2_ASAP7_75t_R g1 (.A(in1), .B(n4), .Y(n1));
  BUFx2_ASAP7_75t_R u1 (.A(n1), .Y(n2));
  AND2x2_ASAP7_75t_R g2 (.A(n2), .B(in2), .Y(n3));
  BUFx2_ASAP7_75t_R u2 (.A(n3), .Y(n4));
  BUFx2_ASAP7_75t_R u3 (.A(n4), .Y(out1));

  AND2x2_ASAP7_75t_R g3 (.A(n7), .B(in3), .Y(n5));
  AND2x2_ASAP7_75t_R g4 (.A(in3), .B(in3), .Y(n6));
  AND2x2_ASAP7_75t_R g5 (.A(n8), .B(n5), .Y(n7));
  AND2x2_ASAP7_75t_R g6 (.A(n6), .B(n5), .Y(n8));
  BUFx2_ASAP7_75t_R u4 (.A(n7), .Y(out2));
endmodule
