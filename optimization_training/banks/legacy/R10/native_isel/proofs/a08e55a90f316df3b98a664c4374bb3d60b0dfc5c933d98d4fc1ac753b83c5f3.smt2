(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv32 32) (_ bv7 32)) (_ bv25 32)))))
(check-sat)
