(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv27 32)) (_ bv37 32)))))
(check-sat)
