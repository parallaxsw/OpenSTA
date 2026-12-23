module top(input CLK, input DE, input D, output Q);
  EDFF u(.CLK(CLK), .DE(DE), .D(D), .Q(Q));
endmodule
