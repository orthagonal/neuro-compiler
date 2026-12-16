(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv18 32)) (_ bv46 32)))))
(check-sat)
