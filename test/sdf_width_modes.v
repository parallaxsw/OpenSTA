module top(input CLK, input D, input SETN, output Q, output Q2);
  PULSE u(.CLK(CLK), .D(D), .SETN(SETN), .Q(Q));
  PULSE peer(.CLK(CLK), .D(D), .SETN(SETN), .Q(Q2));
endmodule
