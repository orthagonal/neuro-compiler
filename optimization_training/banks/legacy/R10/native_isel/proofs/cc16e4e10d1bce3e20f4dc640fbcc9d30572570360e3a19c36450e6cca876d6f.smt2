(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv23 32)) (_ bv41 32)))))
(check-sat)
