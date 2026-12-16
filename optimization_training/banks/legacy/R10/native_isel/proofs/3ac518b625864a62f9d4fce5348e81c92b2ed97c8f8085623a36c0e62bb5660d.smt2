(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (bvsub (_ bv64 32) (_ bv1 32))) (_ bv63 64)))))
(check-sat)
