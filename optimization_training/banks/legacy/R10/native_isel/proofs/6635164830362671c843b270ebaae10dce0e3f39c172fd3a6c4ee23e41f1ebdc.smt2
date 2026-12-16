(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv32 32) (_ bv18 32)) (_ bv14 32)))))
(check-sat)
