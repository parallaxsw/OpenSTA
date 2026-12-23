module genclk_edges_invalid (
  input wire CLK_IN,
  output wire OUT_TWO,
  output wire OUT_FOUR,
  output wire OUT_ZERO,
  output wire OUT_DECREASING,
  output wire OUT_SHIFTS,
  output wire OUT_THREE
);

  GEN_TWO u_two (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_TWO)
  );

  GEN_FOUR u_four (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_FOUR)
  );

  GEN_ZERO u_zero (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_ZERO)
  );

  GEN_DECREASING u_decreasing (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_DECREASING)
  );

  GEN_SHIFTS u_shifts (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_SHIFTS)
  );

  GEN_THREE u_three (
    .CLK_IN(CLK_IN),
    .CLK_OUT(OUT_THREE)
  );

endmodule
