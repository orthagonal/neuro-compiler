(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv1 32)) (_ bv63 32)))))
(check-sat)
