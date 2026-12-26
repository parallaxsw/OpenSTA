// An explicit named header port (IEEE 1364-2005 A.1.4,
// port ::= . port_identifier ( [ port_expression ] )) reached by an ordered
// connection list.
module top (a, y);
 input a;
 output y;
 sub u (a, y);
endmodule

module sub (.px(m), .py(r));
 input m;
 output r;
 INV_X1 g (.A(m), .ZN(r));
endmodule
