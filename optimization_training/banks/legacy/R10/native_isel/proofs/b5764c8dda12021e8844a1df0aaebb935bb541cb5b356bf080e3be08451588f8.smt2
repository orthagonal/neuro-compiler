(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv12 32)) (_ bv52 32)))))
(check-sat)
