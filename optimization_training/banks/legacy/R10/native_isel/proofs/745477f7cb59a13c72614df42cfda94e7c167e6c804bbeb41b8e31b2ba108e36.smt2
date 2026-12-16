(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (bvsub (_ bv64 32) (_ bv18 32))) (_ bv46 64)))))
(check-sat)
