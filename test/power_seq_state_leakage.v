module top (clk, d, q1, qn1, qn2, q3, qn4, q5, qn5);
  input clk, d;
  output q1, qn1, qn2, q3, qn4, q5, qn5;
  DFF_LEAK r1 (.D(d), .CK(clk), .Q(q1), .QN(qn1));
  DFF_LEAK r2 (.D(d), .CK(clk), .QN(qn2));
  DFF_LEAK r3 (.D(d), .CK(clk), .Q(q3));
  DFF_LEAK_QN_NOT_IQ r4 (.D(d), .CK(clk), .QN(qn4));
  DFF_LEAK r5 (.D(d), .CK(clk), .Q(q5), .QN(qn5));
endmodule
