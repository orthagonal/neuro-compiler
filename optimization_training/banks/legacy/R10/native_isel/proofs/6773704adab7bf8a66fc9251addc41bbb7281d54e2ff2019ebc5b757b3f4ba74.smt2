(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv31 32)) (_ bv33 32)))))
(check-sat)
