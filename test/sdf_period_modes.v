module top(input EN, input CLK, input D, input SETN, output Q, output QP);
  PULSE u(.EN(EN), .CLK(CLK), .D(D), .SETN(SETN), .Q(Q));
  PULSE peer(.EN(EN), .CLK(CLK), .D(D), .SETN(SETN), .Q(QP));
endmodule
