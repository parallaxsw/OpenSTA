module sub_mod (clk, a, q);
  input clk, a;
  output q;
  wire comb_out;

  BUF u_comb (.A(a), .Y(comb_out));
  DFF u_seq (.D(comb_out), .CLK(clk), .Q(q));
endmodule

module top (clk, in_a, in_b, seq_out, pad_out, macro_out);
  input clk, in_a, in_b;
  output seq_out, pad_out, macro_out;
  wire clk_int;

  BUF u_clk_buf (.A(clk), .Y(clk_int));
  PAD_IN u_pad (.A(in_a), .Y(pad_out));
  SRAM_MACRO u_macro (.A(in_b), .Y(macro_out));
  sub_mod u_sub (.clk(clk_int), .a(in_a), .q(seq_out));
endmodule
