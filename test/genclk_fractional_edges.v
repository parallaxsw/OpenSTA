module genclk_fractional_edges (
  input wire CLK_IN,
  output wire OUT_FRACTION,
  output wire OUT_THREE
);

  GEN_FRACTION u_fraction (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_FRACTION)
  );

  GEN_THREE u_three (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_THREE)
  );

endmodule
