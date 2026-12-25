module top (clk_a, clk_b, clk_c, clk_d, d, qa, qb, qc, qd);
  input clk_a, clk_b, clk_c, clk_d, d;
  output qa, qb, qc, qd;
  DFF_CKPWR ra (.D(d), .CK(clk_a), .Q(qa));
  DFF_CKPWR rb (.D(d), .CK(clk_b), .Q(qb));
  DFF_CKPWR rc (.D(d), .CK(clk_c), .Q(qc));
  DFF_CKPWR rd (.D(d), .CK(clk_d), .Q(qd));
endmodule
