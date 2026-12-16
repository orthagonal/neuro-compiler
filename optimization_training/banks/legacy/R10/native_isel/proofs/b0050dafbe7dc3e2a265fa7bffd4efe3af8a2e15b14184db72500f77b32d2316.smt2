(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv32 32) (_ bv13 32)) (_ bv19 32)))))
(check-sat)
