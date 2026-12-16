(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv7 32)) (_ bv57 32)))))
(check-sat)
