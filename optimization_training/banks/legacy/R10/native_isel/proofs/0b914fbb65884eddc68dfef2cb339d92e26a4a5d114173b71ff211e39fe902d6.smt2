(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv32 32) (_ bv11 32)) (_ bv21 32)))))
(check-sat)
