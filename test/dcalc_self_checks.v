module top (input clk, output q, output peer_q);
  PULSE_CHECK u (.CLK(clk), .Q(q));
  PULSE_CHECK peer (.CLK(clk), .Q(peer_q));
endmodule
